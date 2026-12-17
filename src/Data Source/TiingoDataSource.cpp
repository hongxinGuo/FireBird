#include "pch.h"

#include "SystemMessage.h"

#include "dataBaseConnector.h"

#include "FinnhubInquiryType.h"
#include "TiingoDataSource.h"

#include "AlpacaDataSource.h"
#include "ContainerTiingoChosenStock.h"
#include "ContainerTiingoStock.h"
#include "ContainerTiingoSymbol.h"
#include "VirtualWebProduct.h"
#include "TiingoStock.h"

#include "InaccessibleSymbol.h"
#include "SystemConfiguration.h"
#include "TiingoFactory.h"
#include "TimeConvert.h"
#include "WorldMarket.h"

using namespace std;


CTiingoDataSource::CTiingoDataSource() {
	m_pTiingoFactory = make_unique<CTiingoFactory>();

	ABSL_DCHECK(gl_systemConfiguration.IsInitialized());
	m_strInquiryFunction = ""; // Tiingo有各种数据，故其前缀由数据申请函数每次设置，不同的前缀申请不同的数据。
	m_token = "859bd66ca24b2a81a2b5f4de6616e2c408b2a769"; // 默认值
	m_lInquiringNumber = 1; // Tiingo实时数据查询数量默认值

	CTiingoDataSource::Reset();

	auto s = gl_systemConfiguration.GetTiingoToken();
	if (!s.empty()) {
		SetToken(s);
	}
	else {
		gl_systemConfiguration.SetTiingoToken(GetToken()); // 如果SystemConfiguration中的Finnhub token为空的话，则使用自带token。
	}
}

bool CTiingoDataSource::Reset() {
	// 目前共七项
	m_fUpdateMarketNews = true;
	m_fUpdateFundamentalDefinitions = true;
	m_fUpdateStockSymbol = true;
	m_fUpdateCryptoSymbol = true;
	m_fUpdateStockDailyMeta = false; // 更新公司Meta由任务决定。
	m_fUpdateDayLine = false; // 更新日线与否由任务决定
	m_fUpdateFinancialState = true;
	m_fUpdateIEXTopOFBook = true;
	m_fEndMarketIEXTopOfBookUpdated = false;

	m_fTiingoDataInquiryFinished = false;

	return true;
}


bool CTiingoDataSource::GenerateInquiryMessage(const chrono::local_seconds& currentTime) {
	const auto llTickCount = GetTickCount();

	if (llTickCount <= (m_PrevInquireTimePoint + gl_systemConfiguration.GetWorldMarketTiingoInquiryTime())) return false;

	m_PrevInquireTimePoint = llTickCount;
	ABSL_DCHECK(!IsInquiring());
	// Ensure we are not in the market reset window before proceeding
	ABSL_DCHECK(currentTime <= GetPrevTime(gl_systemConfiguration.GetWorldMarketResettingTime(), 0h, 10min, 0s)
		|| currentTime >= GetNextTime(gl_systemConfiguration.GetWorldMarketResettingTime(), 0h, 5min, 0s)); // 重启市场时不允许接收网络信息。
	if (GenerateMarketNews()) return true; // Note 此项必须位于第一位，用于判断tiingo账户的类型。
	//if (GeneratePriceSnapshot()) return true; // 申请价格快照数据要位于包含多项申请的项目之首， 每日市场时间十八时之后开始执行
	if (GenerateSupportedTickers()) return true; // 申请今日的有效股票代码表.Note:其中包含大量的退市、pink及中国股市代码，没有具体的财务资料。使用fundamentals/meta中的代码。
	if (GenerateFundamentalDefinition()) return true;
	if (GenerateCompanySymbol()) return true;
	//if (GenerateCryptoSymbol()) return true; //Note:不申请Crypto代码
	if (GenerateChosenStockDayLine()) return true; // 无论免费还是付费，都先申请自选股的日线数据。
	if (gl_systemConfiguration.IsPaidTypeTiingoAccount()) { // 免费账户不申请所有股票的日线数据，付费账户才申请所有股票的日线数据。
		//if (GenerateIEXTopOfBook()) return true; // Note 免费账户的此项数据已经不包含所有股票的即时信息
		if (GeneratePriceSnapshot()) return true; // 申请价格快照数据要位于包含多项申请的项目之首， 每日市场时间十八时之后开始执行。
		if (GenerateDayLine()) return true; // 申请日线数据要位于包含多项申请的项目之首， 每日市场时间十八时之后开始执行。Note:免费账户只更新自选股的日线
		if (GenerateStockDailyMeta()) return true; // 公司Meta数据申请要位于包含多项申请的项目之首， 每日市场时间十八时之后开始执行。
		if (GenerateFinancialState()) return true;
	}

	ABSL_DCHECK(!IsInquiring());
	if (!m_fTiingoDataInquiryFinished) {
		gl_systemMessage.PushInformationMessage("Tiingo data inquiry finished");
		gl_systemMessage.SetCurrentTiingoFunction("idling");
		m_fTiingoDataInquiryFinished = true;
		return false;
	}
	return false;
}

bool CTiingoDataSource::GenerateMarketNews() {
	auto isUpdateNeeded = [this]() { return IsUpdateMarketNews(); };
	auto createProduct = [this](int inquireType) {
		return m_pTiingoFactory->CreateProduct(gl_pWorldMarket, inquireType);
	};
	return GenerateSimpleInquiry(
		MARKET_NEWS_,
		isUpdateNeeded,
		createProduct,
		[] { gl_systemMessage.SetCurrentTiingoFunction("Market news"); }
	);
}

bool CTiingoDataSource::GenerateSupportedTickers() {
	auto isUpdateNeeded = [this]() { return IsUpdateSupportedTickers(); };
	auto createProduct = [this](int inquireType) {
		return m_pTiingoFactory->CreateProduct(gl_pWorldMarket, inquireType);
	};
	return GenerateSimpleInquiry(
		SYMBOL_LOOKUP_,
		isUpdateNeeded,
		createProduct,
		[] { gl_systemMessage.SetCurrentTiingoFunction("Supported tickers"); }
	);
}

bool CTiingoDataSource::GenerateFundamentalDefinition() {
	auto isUpdateNeeded = [this]() { return IsUpdateFundamentalDefinition(); };
	auto createProduct = [this](int inquireType) {
		return m_pTiingoFactory->CreateProduct(gl_pWorldMarket, inquireType);
	};
	return GenerateSimpleInquiry(
		TIINGO_FUNDAMENTAL_DEFINITION_,
		isUpdateNeeded,
		createProduct,
		[] { gl_systemMessage.SetCurrentTiingoFunction("Fundamental Definition"); }
	);
}

bool CTiingoDataSource::GenerateCompanySymbol() {
	auto isUpdateNeeded = [this]() { return IsUpdateStockSymbol(); };
	auto setUpdated = [this]() { return SetUpdateStockSymbol(false); };
	auto createProduct = [this](int inquireType) {
		return m_pTiingoFactory->CreateProduct(gl_pWorldMarket, inquireType);
	};
	auto reportMsg1 = []() { return gl_systemMessage.PushInformationMessage("Tiingo symbol needn't update"); };

	return GenerateSimpleInquiryWithCheck(
		STOCK_SYMBOLS_,
#ifdef _DEBUG
		[]() { return true; }, // 调试时总是允许
#else
		[]() { return gl_systemConfiguration.GetTiingoFundamentalsMetaUpdateDate() < gl_pWorldMarket->GetMarketDate(); },
#endif
		setUpdated,
		reportMsg1,
		isUpdateNeeded,
		createProduct,
		[] { gl_systemMessage.SetCurrentTiingoFunction("Stock Symbol"); }

	);
}

bool CTiingoDataSource::GenerateCryptoSymbol() {
	auto isUpdateNeeded = [this]() { return IsUpdateCryptoSymbol(); };
	auto setUpdated = [this]() { return SetUpdateCryptoSymbol(false); };
	auto createProduct = [this](int inquireType) {
		return m_pTiingoFactory->CreateProduct(gl_pWorldMarket, inquireType);
	};
	auto reportMsg1 = []() { return gl_systemMessage.PushInformationMessage("Tiingo crypto symbol needn't update"); };

	return GenerateSimpleInquiryWithCheck(
		CRYPTO_SYMBOLS_,
		[]() { return gl_systemConfiguration.GetTiingoCryptoSymbolUpdateDate() < gl_pWorldMarket->GetMarketDate(); },
		setUpdated,
		reportMsg1,
		isUpdateNeeded,
		createProduct,
		[] { gl_systemMessage.SetCurrentTiingoFunction("Crypto symbol"); }

	);
}

///////////////////////////////////////////////////////////////////////////////////////
///
/// 免费账户的此项数据已经不包含所有股票的即时信息，中止此项任务。
/// 函数直接返回false
///
///////////////////////////////////////////////////////////////////////////////////////
bool CTiingoDataSource::GenerateIEXTopOfBook() {
	auto isUpdateNeeded = [this]() { return IsUpdateIEXTopOfBook(); };
	auto createProduct = [this](int inquireType) {
		return m_pTiingoFactory->CreateProduct(gl_pWorldMarket, inquireType);
	};

	return GenerateSimpleInquiry(
		TIINGO_IEX_TOP_OF_BOOK_,
		isUpdateNeeded,
		createProduct,
		[] { gl_systemMessage.SetCurrentTiingoFunction("IEX top of book"); }
	);
}

bool CTiingoDataSource::GenerateStockDailyMeta() {
	bool fHaveInquiry = false;
	size_t lStockSetSize = gl_pDataContainerTiingoStock->Size();
	constexpr int iInquireType = TIINGO_STOCK_DAILY_META_;

	ABSL_DCHECK(!IsInquiring());
	if (IsUpdateStockDailyMeta()) {
		size_t currentUpdatePos;
		bool fFound = false;
		CTiingoStockPtr pTiingoStock;
		for (currentUpdatePos = 0; currentUpdatePos < lStockSetSize; currentUpdatePos++) {
			pTiingoStock = gl_pDataContainerTiingoStock->GetStock(currentUpdatePos);
			if (pTiingoStock->IsUpdateStockDailyMeta() && !gl_tiingoInaccessibleStock.IsInaccessible(TIINGO_STOCK_DAILY_META_, pTiingoStock->GetSymbol())) {
				if (gl_systemConfiguration.IsPaidTypeTiingoAccount()) { // 如果是付费账户的话，更新所有股票
					fFound = true;
					break;
				}
				if (gl_pDataContainerTiingoChosenStock->IsSymbol(pTiingoStock->GetSymbol())) { // 免费账户只更新自选股，保证每月新代码不超过500个。
					fFound = true;
					break;
				}
				pTiingoStock->SetUpdateStockDailyMeta(false);
			}
		}
		if (fFound) {
			fHaveInquiry = true;
			const CVirtualWebProductPtr p = m_pTiingoFactory->CreateProduct(gl_pWorldMarket, iInquireType);
			p->SetIndex(currentUpdatePos);
			StoreInquiry(p);
			string s = "daily meta: ";
			s += pTiingoStock->GetSymbol();
			gl_systemMessage.SetCurrentTiingoFunction(s);
		}
		else {
			gl_systemMessage.SetCurrentTiingoFunction("");
			SetUpdateStockDailyMeta(false);
			const string str = "Tiingo stock daily meta updated";
			gl_systemMessage.PushInformationMessage(str);
		}
	}
	return fHaveInquiry;
}

bool CTiingoDataSource::GenerateStockDailyMetaFreeAccount() {
	bool fHaveInquiry = false;
	size_t lStockSetSize = gl_pDataContainerTiingoStock->Size();
	constexpr int iInquireType = TIINGO_STOCK_DAILY_META_;

	ABSL_DCHECK(!IsInquiring());
	if (IsUpdateStockDailyMeta()) {
		size_t currentUpdatePos;
		bool fFound = false;
		CTiingoStockPtr pTiingoStock;
		for (currentUpdatePos = 0; currentUpdatePos < lStockSetSize; currentUpdatePos++) {
			pTiingoStock = gl_pDataContainerTiingoStock->GetStock(currentUpdatePos);
			if (pTiingoStock->IsUpdateStockDailyMeta() && !gl_tiingoInaccessibleStock.IsInaccessible(TIINGO_STOCK_DAILY_META_, pTiingoStock->GetSymbol())) {
				if (gl_pDataContainerTiingoNewSymbol->IsSymbol(pTiingoStock->GetSymbol())) { // 免费账户只更新本日新出现的新股票，保证每月新代码不超过500个。
					fFound = true;
					break;
				}
				pTiingoStock->SetUpdateStockDailyMeta(false); // 免费账户不更新旧股票
			}
		}
		if (fFound) {
			fHaveInquiry = true;
			const CVirtualWebProductPtr p = m_pTiingoFactory->CreateProduct(gl_pWorldMarket, iInquireType);
			p->SetIndex(currentUpdatePos);
			StoreInquiry(p);
			string s = "daily meta: ";
			s += pTiingoStock->GetSymbol();
			gl_systemMessage.SetCurrentTiingoFunction(s);
		}
		else {
			gl_systemMessage.SetCurrentTiingoFunction("");
			SetUpdateStockDailyMeta(false);
			const string str = "Tiingo stock daily meta updated";
			gl_systemMessage.PushInformationMessage(str);
		}
	}
	return fHaveInquiry;
}

bool CTiingoDataSource::GenerateStockDailyMetaPaidAccount() {
	bool fHaveInquiry = false;
	size_t lStockSetSize = gl_pDataContainerTiingoStock->Size();
	constexpr int iInquireType = TIINGO_STOCK_DAILY_META_;

	ABSL_DCHECK(!IsInquiring());
	if (IsUpdateStockDailyMeta()) {
		size_t currentUpdatePos;
		bool fFound = false;
		CTiingoStockPtr pTiingoStock;
		for (currentUpdatePos = 0; currentUpdatePos < lStockSetSize; currentUpdatePos++) {
			pTiingoStock = gl_pDataContainerTiingoStock->GetStock(currentUpdatePos);
			if (pTiingoStock->IsUpdateStockDailyMeta() && !gl_tiingoInaccessibleStock.IsInaccessible(TIINGO_STOCK_DAILY_META_, pTiingoStock->GetSymbol())) {
				fFound = true;
			}
		}
		if (fFound) {
			fHaveInquiry = true;
			const CVirtualWebProductPtr p = m_pTiingoFactory->CreateProduct(gl_pWorldMarket, iInquireType);
			p->SetIndex(currentUpdatePos);
			StoreInquiry(p);
			string s = "daily meta: ";
			s += pTiingoStock->GetSymbol();
			gl_systemMessage.SetCurrentTiingoFunction(s);
		}
		else {
			gl_systemMessage.SetCurrentTiingoFunction("");
			SetUpdateStockDailyMeta(false);
			const string str = "Tiingo stock daily meta updated";
			gl_systemMessage.PushInformationMessage(str);
		}
	}
	return fHaveInquiry;
}

bool CTiingoDataSource::GeneratePriceSnapshot() {
	auto isUpdateNeeded = [this]() { return IsUpdatePriceSnapshot(); };
	auto createProduct = [this](int inquireType) {
		return m_pTiingoFactory->CreateProduct(gl_pWorldMarket, inquireType);
	};
	return GenerateSimpleInquiry(
		TIINGO_PRICE_SNAPSHOT_,
		isUpdateNeeded,
		createProduct,
		[] { gl_systemMessage.SetCurrentTiingoFunction("Price snapshot"); }
	);
}

bool CTiingoDataSource::GenerateChosenStockDayLine() {
	bool fHaveInquiry = false;
	size_t lStockSetSize = gl_pDataContainerTiingoChosenStock->Size();
	constexpr int iInquireType = STOCK_PRICE_CANDLES_;

	ABSL_DCHECK(!IsInquiring());
	if (IsUpdateChosenStockDayLine()) {
		CTiingoStockPtr pTiingoStock;
		bool fFound = false;
		for (size_t currentUpdatePos = 0; currentUpdatePos < lStockSetSize; currentUpdatePos++) {
			pTiingoStock = gl_pDataContainerTiingoChosenStock->GetStock(currentUpdatePos);
			if (pTiingoStock->IsUpdateDayLine()) {
				fFound = true;
				break;
			}
		}
		if (fFound) {
			fHaveInquiry = true;
			const CVirtualWebProductPtr p = m_pTiingoFactory->CreateProduct(gl_pWorldMarket, iInquireType);
			p->SetIndex(gl_pDataContainerTiingoStock->GetOffset(pTiingoStock));// 设置的是在总股票集中的位置，因处理日线数据时是用的总股票集
			StoreInquiry(p);
			string s = "Day line: ";
			s += pTiingoStock->GetSymbol();
			gl_systemMessage.SetCurrentTiingoFunction(s);
		}
		else {
			gl_systemMessage.SetCurrentTiingoFunction("");
			SetUpdateChosenStockDayLine(false);
			string str = std::format("Tiingo chosen stock dayLine Updated");
			gl_systemMessage.PushInformationMessage(str);
		}
	}
	return fHaveInquiry;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//
// 
// 付费账户下载所有日线，免费账户仅下载自选股票的日线。
//
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
bool CTiingoDataSource::GenerateDayLine() {
	static int s_dayLineInquired = 0;
	bool fHaveInquiry = false;
	size_t lStockSetSize = gl_pDataContainerTiingoStock->Size();
	constexpr int iInquireType = STOCK_PRICE_CANDLES_;

	ABSL_DCHECK(!IsInquiring());
	if (IsUpdateDayLine()) {
		if (IsUpdatePriceSnapshot()) return false; // 申请日线数据前，先申请价格快照数据，保证日线数据的完整性。
		if (gl_pAlpacaDataSource->IsUpdateStockDayLine()) return false; // 申请日线数据前，先申请Alpaca的日线数据，保证日线数据的完整性。
		size_t currentUpdatePos;
		CTiingoStockPtr pTiingoStock;
		bool fFound = false;
		for (currentUpdatePos = 0; currentUpdatePos < lStockSetSize; currentUpdatePos++) {
			pTiingoStock = gl_pDataContainerTiingoStock->GetStock(currentUpdatePos);
			if (pTiingoStock->IsUpdateDayLine()) {
				if (gl_systemConfiguration.IsPaidTypeTiingoAccount()) { // 付费账户下载所有股票的日线
					fFound = true;
					break;
				}
				if (gl_pDataContainerTiingoChosenStock->IsSymbol(pTiingoStock->GetSymbol())) { // 免费账户只更新自选股的日线
					fFound = true;
					break;
				}
				pTiingoStock->SetUpdateDayLine(false);
			}
		}
		if (fFound) {
			fHaveInquiry = true;
			const CVirtualWebProductPtr p = m_pTiingoFactory->CreateProduct(gl_pWorldMarket, iInquireType);
			p->SetIndex(currentUpdatePos);
			StoreInquiry(p);
			s_dayLineInquired++;
			string s = "Day line: ";
			s += pTiingoStock->GetSymbol();
			gl_systemMessage.SetCurrentTiingoFunction(s);
		}
		else {
			gl_systemMessage.SetCurrentTiingoFunction("");
			SetUpdateDayLine(false);
			string str = std::format("{:d} Tiingo stock dayLine Updated", s_dayLineInquired);
			gl_systemMessage.PushInformationMessage(str);
			s_dayLineInquired = 0;
		}
	}
	return fHaveInquiry;
}

bool CTiingoDataSource::GenerateFinancialState() {
	bool fHaveInquiry = false;
	size_t lStockSetSize = gl_pDataContainerTiingoStock->Size();
	constexpr int iInquireType = TIINGO_FINANCIAL_STATEMENT_;

	ABSL_DCHECK(!IsInquiring());
	if (IsUpdateFinancialState()) {
		size_t currentUpdatePos;
		bool fFound = false;
		CTiingoStockPtr pTiingoStock;
		for (currentUpdatePos = 0; currentUpdatePos < lStockSetSize; currentUpdatePos++) {
			pTiingoStock = gl_pDataContainerTiingoStock->GetStock(currentUpdatePos);
			if (pTiingoStock->IsUSMarketStock() && pTiingoStock->IsUpdateFinancialState()) { //Note: 仅更新美国市场中的股票的财务报表，其他证券不更新。
				if (gl_systemConfiguration.IsTiingoAccountAddOnPaid()) {
					fFound = true;
					break;
				}
				pTiingoStock->SetUpdateFinancialState(false); // 免费账户不更新
			}
		}
		if (fFound) {
			fHaveInquiry = true;
			const CVirtualWebProductPtr p = m_pTiingoFactory->CreateProduct(gl_pWorldMarket, iInquireType);
			p->SetIndex(currentUpdatePos);
			StoreInquiry(p);
			string s = "Financial statement: ";
			s += pTiingoStock->GetSymbol();
			gl_systemMessage.SetCurrentTiingoFunction(s);
		}
		else {
			gl_systemMessage.SetCurrentTiingoFunction("");
			SetUpdateFinancialState(false);
			const string str = "Tiingo financial statements Updated";
			gl_systemMessage.PushInformationMessage(str);
		}
	}
	return fHaveInquiry;
}
