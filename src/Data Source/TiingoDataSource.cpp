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
#include "log.h"
#include "SystemConfiguration.h"
#include "TiingoFactory.h"
#include "TimeConvert.h"
#include "JsonParse.h"
#include "WorldMarket.h"

using namespace std;

namespace {
	map<string, enum_ErrorMessageData> mapTiingoErrorMap{
		{ "You have run over your 500 symbol look up for this month. Please upgrade at", ERROR_TIINGO_REACH_MAX_SYMBOL_LIMIT_ }, // http状态码：200
		{ "API limit reached.please try again later.Remaining limit:0", ERROR_TIINGO_REACH_MAX_API_LIMIT_ }, // http状态码：200
		{ "Error: Endpoint only available for US and US-listed Stocks", ERROR_TIINGO_ENDPOINT_ONLY_FOR_US_LISTED_STOCK_ }, // http状态码：400
		{ "Please supply a token", ERROR_TIINGO_MISSING_API_KEY_ }, // http状态码：403
		{ "You do not have permission to access the News API", ERROR_TIINGO_NO_RIGHT_TO_ACCESS_ }, // http状态码：403
		{ "Error: Free and Power plans are limited to the DOW 30. If you would like access to all supported tickers, then please E-mail support@tiingo.com to get the Fundamental Data API added as an add-on service.", ERROR_TIINGO_ADD_ON_PERMISSION_NEEDED_ }, // http状态码：403
		{ "Not found.", ERROR_TIINGO_SYMBOL_NOT_FOUND_ }, // http状态码：404
		{ "Error: resampleFreq must be in 'Min' or 'Hour' only", ERROR_TIINGO_FREQUENCY_ },
		{ "Error: You have run over your monthly bandwidth allocation. Please upgrade at https://api.tiingo.com/pricing to have your limits increased.", ERROR_TIINGO_REACH_MAX_BANDWIDTH_LIMIT_ }, // http状态码：429
		{ "", ERROR_TIINGO_INQUIRE_RATE_TOO_HIGH_ }
	};
}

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

void CTiingoDataSource::CheckWebData(const string& text) {
	ABSL_DCHECK(m_pCurrentProduct != nullptr);

	string s2;
	string str;
	string strView;
	long l;

	m_eErrorMessageData = ERROR_NO_ERROR_;
	// 第一次switch处理非json数据格式的错误
	switch (m_lHTTPStatusCode) {
	case 200:
		if (gl_systemConfiguration.IsPaidTypeTiingoAccount()) return; // 付费账户直接返回
		if (text.length() == 137) { // 此项为非json格式数据
			s2 = text.substr(0, 75); // 只使用前75个字符
			if (s2 == "You have run over your 500 symbol look up for this month. Please upgrade at") { 	// 达到代码限制
				gl_systemMessage.PushInnerSystemInformationMessage("Tiingo symbol reach 500");
				gl_errorLogger->warn("{}", s2);
				m_eErrorMessageData = ERROR_TIINGO_REACH_MAX_SYMBOL_LIMIT_;
				return;
			}
		}
		break;
	case 400: // bad request
		if (text.length() == 62) {
			if (text == R"(["Error: Endpoint only available for US and US-listed Stocks"])") { 	// 非美国股票不提供此项数据
				gl_systemMessage.PushInnerSystemInformationMessage("Error: Endpoint only available for US and US - listed Stocks");
				s2 = strView;
				gl_errorLogger->warn("{}", s2);
				m_eErrorMessageData = ERROR_TIINGO_ENDPOINT_ONLY_FOR_US_LISTED_STOCK_;
				return;
			}
		}
		break;
	case 403: // Forbidden
		if (text.length() == 34) {
			if (text == R"({"detail":"Please supply a token"})") { 	// 需要令牌
				gl_systemMessage.PushErrorMessage("Tiingo missing API key");
				m_pCurrentProduct->SetReceivedDataStatus(NO_ACCESS_RIGHT_);
				gl_errorLogger->warn("{}", text);
				m_eErrorMessageData = ERROR_TIINGO_MISSING_API_KEY_;
				return;
			}
		}
		if (text.length() == 62) {
			if (text == R"({"detail":"You do not have permission to access the News API"})") { 	// 非美国股票不提供此项数据
				gl_systemMessage.PushInnerSystemInformationMessage("Tiingo free account no right to access News API");
				m_pCurrentProduct->SetReceivedDataStatus(NO_ACCESS_RIGHT_);
				gl_errorLogger->warn("{}", text);
				m_eErrorMessageData = ERROR_TIINGO_NO_RIGHT_TO_ACCESS_;
				return;
			}
		}
		if (text.length() == 216) {
			if (text == R"({"detail":"Error: Free and Power plans are limited to the DOW 30. If you would like access to all supported tickers, then please E-mail support@tiingo.com to get the Fundamental Data API added as an add-on service."})") { 	// 非美国股票不提供此项数据
				gl_systemMessage.PushInnerSystemInformationMessage("Tiingo Add-on permission needed");
				m_pCurrentProduct->SetReceivedDataStatus(NO_ACCESS_RIGHT_);
				gl_systemConfiguration.SetTiingoAccountAddOnPaid(false);
				gl_errorLogger->warn("{}", text);
				m_eErrorMessageData = ERROR_TIINGO_ADD_ON_PERMISSION_NEEDED_;
				return;
			}
		}

		l = std::min(text.length(), static_cast<size_t>(30));
		s2 = text.substr(0, l); //
		str = "Warning: Tiingo no handled ";
		str += s2;
		str += "  " + m_pCurrentProduct->GetInquiry();
		gl_systemMessage.PushInnerSystemInformationMessage(str);
		gl_errorLogger->warn("{}", str);
		m_eErrorMessageData = ERROR_TIINGO_NOT_HANDLED_;
		return;
	case 404:
		if (text.substr().starts_with(R"({"detail":"Not found."})") || text.substr().ends_with("not found\"}")) { 	//
			str = "Warning: Tiingo symbol not exist: ";
			str += m_pCurrentProduct->GetInquiry();
			gl_systemMessage.PushInnerSystemInformationMessage(str);
			gl_errorLogger->warn("{}", str);
			m_eErrorMessageData = ERROR_TIINGO_SYMBOL_NOT_FOUND_;
			m_pCurrentProduct->AddInaccessibleSymbol();
			m_pCurrentProduct->SetReceivedDataStatus(NO_ACCESS_RIGHT_);
		}
		else {
			str = "No right to access: " + m_pCurrentProduct->GetInquiry() + "Error message: "
			+ text.substr(0, 50);
			gl_systemMessage.PushInnerSystemInformationMessage(str);
			gl_errorLogger->warn("{}", str);
			m_eErrorMessageData = ERROR_TIINGO_NO_RIGHT_TO_ACCESS_; // 目前日线数据无申请权利时返回错误代码404。
		}
		return;
	case 429:
		if (text.length() == 152) {
			if (text == R"({"detail":"Error: You have run over your monthly bandwidth allocation. Please upgrade at https://api.tiingo.com/pricing to have your limits increased."})") { 	//
				str = "Warning: Tiingo run over your monthly bandwidth";
				gl_systemMessage.PushInnerSystemInformationMessage(str);
				gl_errorLogger->warn("{}", str);
				m_pCurrentProduct->SetReceivedDataStatus(ERROR_TIINGO_REACH_MAX_BANDWIDTH_LIMIT_);
				m_eErrorMessageData = ERROR_TIINGO_REACH_MAX_BANDWIDTH_LIMIT_;
				return;
			}
		}
		break;
	case 500: // 
		break;
	default:
		l = text.length() > 30 ? 30 : text.length();
		s2 = text.substr(0, l);
		str = "Warning: Tiingo no handled ";
		str += s2;
		str += "  " + m_pCurrentProduct->GetInquiry();
		gl_systemMessage.PushInnerSystemInformationMessage(str);
		gl_errorLogger->warn("{}", str);
		m_eErrorMessageData = ERROR_TIINGO_NOT_HANDLED_;
		return;
	}

	nlohmannJson js;
	if (!CreateJsonWithNlohmann(js, text)) { // 非json制式，不应该出现。
		m_eErrorMessageData = ERROR_NO_ERROR_;
		return; // 暂时返回正确
	}

	try {
		string_view sView;
		size_t iStringViewLength;
		long long statusCode;
		string error = js.at("detail");
		int i;
		try {
			m_eErrorMessageData = mapTiingoErrorMap.at(error);
		} catch (exception&) {
			m_eErrorMessageData = ERROR_TIINGO_NOT_HANDLED_;
		}

		string s;
		switch (m_eErrorMessageData) {
		case ERROR_TIINGO_NO_RIGHT_TO_ACCESS_:// 无权申请
			m_pCurrentProduct->SetReceivedDataStatus(NO_ACCESS_RIGHT_);
			if (m_pCurrentProduct->CheckInaccessible()) {
				// 如果系统报告无权查询此类数据, 目前先在软件系统消息中报告
				s = "No right to access: ";
				s += m_pCurrentProduct->GetInquiry();
				s += ",  Exchange = ";
				s += m_pCurrentProduct->GetInquiringExchange();
				gl_systemMessage.PushInnerSystemInformationMessage(s);
			}
			break;
		case ERROR_TIINGO_ADD_ON_PERMISSION_NEEDED_: // Add-on permission needed
			m_pCurrentProduct->SetReceivedDataStatus(NO_ACCESS_RIGHT_);
			// 如果系统报告无权查询此类数据, 目前先在软件系统消息中报告
			s = "No right to access: ";
			s += m_pCurrentProduct->GetInquiry();
			s += ",  Exchange = ";
			s += m_pCurrentProduct->GetInquiringExchange();
			gl_systemMessage.PushInnerSystemInformationMessage(s);
			break;
		case ERROR_TIINGO_MISSING_API_KEY_: // 缺少API key
			gl_systemMessage.PushErrorMessage("Tiingo missing API key");
			m_pCurrentProduct->SetReceivedDataStatus(NO_ACCESS_RIGHT_);
			break;
		case ERROR_TIINGO_REACH_MAX_BANDWIDTH_LIMIT_: // 用尽了每月数据使用量 HTTP status code: 429
			ABSL_DCHECK(m_lHTTPStatusCode == 429);
			gl_systemMessage.PushErrorMessage("Tiingo run over monthly bandwidth allocation");
			m_pCurrentProduct->SetReceivedDataStatus(ERROR_TIINGO_REACH_MAX_BANDWIDTH_LIMIT_);
			break;
		case ERROR_TIINGO_INQUIRE_RATE_TOO_HIGH_:// 申请频率超高
			// 降低查询频率200ms。
			// todo 这里最好只向系统报告频率超出，由系统决定如何修正。
			i = gl_systemConfiguration.GetWorldMarketTiingoInquiryTime().count();
			gl_systemConfiguration.SetWorldMarketTiingoInquiryTime(i + 200);
			break;
		case ERROR_TIINGO_SYMBOL_NOT_FOUND_:
			m_pCurrentProduct->AddInaccessibleSymbol();
			m_pCurrentProduct->SetReceivedDataStatus(NO_ACCESS_RIGHT_);
			gl_systemMessage.PushInnerSystemInformationMessage("Tiingo symbol not exist");
			break;
		case ERROR_TIINGO_NOT_HANDLED_: // error not handled
			if (text.length() > 50) iStringViewLength = 50;
			else iStringViewLength = text.length();
			sView = text.substr(0, iStringViewLength);
			s2 = sView;
			statusCode = m_lHTTPStatusCode.load();
			gl_errorLogger->warn("TiingoDataSource Error status not handled http status code = {} message = {}", statusCode, s2);
			ReportErrorNotHandled(error);
			break;
		default: // 缺省情况不应该出现
			ABSL_DCHECK(false);
			break;
		}
	} catch (nlohmannJson::exception&) { // no error. do nothing
		m_eErrorMessageData = ERROR_NO_ERROR_;
	}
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
	if (GenerateCryptoSymbol()) return true;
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
			if (pTiingoStock->IsUSMarket() && pTiingoStock->IsUpdateFinancialState()) {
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
