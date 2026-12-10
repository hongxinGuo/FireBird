#include "pch.h"

#include "AlpacaDataSource.h"

#include "FinnhubInquiryType.h"
#include "WorldMarket.h"
#include "VirtualWebProduct.h"
#include "AlpacaFactory.h"
#include "TiingoStock.h"
#include "ContainerTiingoStock.h"
#include "ContainerAlpacaStockSymbol.h"
#include "log.h"

#include "SystemConfiguration.h"
#include "SystemMessage.h"
#include "TiingoDataSource.h"

CAlpacaDataSource::CAlpacaDataSource() {
	m_pAlpacaFactory = std::make_unique<CAlpacaFactory>();

	ABSL_DCHECK(gl_systemConfiguration.IsInitialized());
	m_strInquiryFunction = ""; // Alpaca有各种数据，故其前缀由数据申请函数每次设置，不同的前缀申请不同的数据。
	m_strHeaders = "";
	m_token = "";
	m_lInquiringNumber = 1; // Alpaca实时数据查询数量默认值

	CAlpacaDataSource::Reset();

	auto s = gl_systemConfiguration.GetAlpacaApiKey();
	if (!s.empty()) {
		SetApiKey(s);
	}
	else {
		gl_dailyWebLogger->warn("Alpaca missing api key");
		gl_systemMessage.PushErrorMessage("Alpaca missing api key");
	}
	s = gl_systemConfiguration.GetAlpacaSecretKey();
	if (!s.empty()) {
		SetSecretKey(s);
	}
	else {
		gl_dailyWebLogger->warn("Alpaca missing secret key");
		gl_systemMessage.PushErrorMessage("Alpaca missing secret key");
	}
}

bool CAlpacaDataSource::Reset() {
	m_bUpdateTradingAsset = true;
	m_fUpdateStockDayLine = false;// 更新日线时间由任务决定
	m_fAlpacaDataInquiryFinished = false;

	m_iDayLineInquired = 0;

	return true;
}

bool CAlpacaDataSource::GenerateInquiryMessage(const local_seconds& lCurrentTime) {
	const auto llTickCount = GetTickCount();

	if (llTickCount <= (m_PrevInquireTimePoint + gl_systemConfiguration.GetWorldMarketAlpacaInquiryTime())) return false;
	m_PrevInquireTimePoint = llTickCount;
	ABSL_DCHECK(!IsInquiring());
	if (GenerateTradingAsset()) return true;
	if (GenerateStockDayLine()) return true;

	ABSL_DCHECK(!IsInquiring());
	if (!m_fAlpacaDataInquiryFinished) {
		gl_systemMessage.PushInformationMessage("Alpaca data inquiry finished");
		gl_systemMessage.SetCurrentAlpacaFunction("idling");
		m_fAlpacaDataInquiryFinished = true;
	}
	return false;
}

bool CAlpacaDataSource::GenerateTradingAsset() {
	auto isUpdateNeeded = [this]() { return IsUpdateTradingAsset(); };
	auto createProduct = [this](int inquireType) {
		return m_pAlpacaFactory->CreateProduct(gl_pWorldMarket, inquireType);
	};
	return GenerateSimpleInquiry(
		ALPACA_TRADING_ASSET_,
		isUpdateNeeded,
		createProduct,
		[] {
			gl_systemMessage.SetCurrentAlpacaFunction("Trading asset");
		}
	);
}

bool CAlpacaDataSource::GenerateStockDayLine() {
	const auto size = gl_pDataContainerTiingoStock->Size();
	bool haveInquiry = false;
	CTiingoStockPtr item;
	if (IsUpdateStockDayLine()) {
		if (gl_pTiingoDataSource->IsUpdatePriceSnapshot()) return false; // 申请Alpaca日线数据前，先申请Tiingo价格快照数据，保证日线数据的完整性。
		ABSL_DCHECK(gl_pTiingoDataSource->IsUpdateDayLine()); // Alpaca日线数据申请必须在Tiingo日线数据申请之前。
		bool found = false;
		size_t pos;
		for (pos = 0; pos < size; ++pos) {
			item = gl_pDataContainerTiingoStock->GetItem(pos);
			if (item->IsUpdateDayLine()) {
				// Alpaca活跃证券中有大量option、ETF、债券等其他品种，只能作为辅助信息来源。
				if (gl_pDataContainerAlpacaStockSymbol->IsSymbol(item->GetSymbol())) { // 如果同时alpaca证券集中有才申请。
					found = true;
					break;
				}
			}
		}
		if (found) {
			auto product = m_pAlpacaFactory->CreateProduct(gl_pWorldMarket, STOCK_PRICE_CANDLES_);
			product->SetIndex(pos);
			StoreInquiry(product);
			std::string str = "DayLine:";
			str += item->GetSymbol();
			gl_systemMessage.SetCurrentAlpacaFunction(str);
			haveInquiry = true;
		}
		else {
			SetUpdateStockDayLine(false);
			string msg = std::format("Alpaca dayline updated, inquired number:{:d}, saved number:{:d}", GetDayLineInquired(), gl_pWorldMarket->GetDayLineSaved());
			ReportFinishedMsg(msg);
			haveInquiry = false;
		}
	}
	return haveInquiry;
}
