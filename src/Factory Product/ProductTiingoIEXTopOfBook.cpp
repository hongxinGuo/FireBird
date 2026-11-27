//////////////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// Tiingo IEX last top of book。
///
/// 目前每天能够更新的总数大致是2万，其中在股票代码中的大致为六千多。
/// 闭市后可以使用此数据来更新当天的日线数据。
/// Note: tiingo IEX top of book缺乏分拆信息，且会更新已退市的股票（无意义的数据），不使用这种数据来更新日线资料，，只用于更新实时数据。
///
///////////////////////////////////////////////////////////////////////////////////////////////////////////////
#include "pch.h"

#include"jsonParse.h"

#include "ProductTiingoIEXTopOFBook.h"
#include "TiingoIEXTopOFBook.h"

#include "TiingoDataSource.h"

#include"simdjsonGetValue.h"
#include "WorldMarket.h"
#include "ContainerTiingoStock.h"
#include "SystemMessage.h"
#include "TiingoStock.h"
#include "TimeConvert.h"
#include"cpr/cpr.h"

using namespace std;
using namespace simdjson;

CProductTiingoIEXTopOfBook::CProductTiingoIEXTopOfBook() {
	m_strInquiryFunction = "https://api.tiingo.com/iex?";
}

void CProductTiingoIEXTopOfBook::InquireData(std::stop_token st) {
	auto inquireStrings = CreateMessage();
	for (const auto& inquiry : *inquireStrings) {
		if (st.stop_requested()) break;
		string s = inquiry + "&token=" + gl_pTiingoDataSource->GetToken();
		m_r = cpr::Get(cpr::Url{ s },
		               cpr::Timeout{ 60000 },       // 60s
		               cpr::ConnectTimeout{ 60000 }, // 60s
									 cpr::ProgressCallback([st](cpr::cpr_off_t downloadTotal, cpr::cpr_off_t downloadNow, cpr::cpr_off_t uploadTotal, cpr::cpr_off_t uploadNow, intptr_t userdata) {
										 gl_pTiingoDataSource->SetDownLoadNow(static_cast<int>(downloadNow));
										 return !st.stop_requested();
										 })
		);

		if (IsWebError()) {
			WebStatusCheck(m_r);
		}

		int i = 0;
		const auto pvTiingoIEXTopOFBook = Parse(m_r.text);
		auto lNewestTradeDay = gl_pWorldMarket->GetCurrentTradeDate();
		auto st = gl_pWorldMarket->ToUTCTime(toLocalDateTime(lNewestTradeDay, chrono::local_seconds(chrono::seconds(0)))); // 使用当日数据，无论是否是闭市后的数据。
		if (pvTiingoIEXTopOFBook->empty()) return;
		for (auto& pIEXTopOFBook : *pvTiingoIEXTopOFBook) {
			if (pIEXTopOFBook->m_timeStamp < st) continue; // 只使用不早于一天的实时数据
			if (!gl_pDataContainerTiingoStock->IsSymbol(pIEXTopOFBook->m_strTicker)) continue; // 只更新已有代码
			auto pTiingoStock = gl_pDataContainerTiingoStock->GetStock(pIEXTopOFBook->m_strTicker);
			pTiingoStock->UpdateRTData(pIEXTopOFBook);
			i++;
		}
		if (gl_pWorldMarket->GetMarketTime() < local_seconds{ 18h + 5min + 0s }) { // 18点5分前存储此数据，之后无需存储
			//gl_pWorldMarket->SetBuildTodayTiingoDayLine(true);
		}
	}
}

void CProductTiingoIEXTopOfBook::WebStatusCheck(cpr::Response& r) {
	switch (r.status_code) {
	case 0:
		ReportWebError();
		break;
	case 403: // forbidden
		m_iReceivedDataStatus = NO_ACCESS_RIGHT_;
		break;
	default:
		ReportWebError();
		break;
	}
}

shared_ptr<vector<string>> CProductTiingoIEXTopOfBook::CreateMessage() {
	m_strInquiringSymbol = "All";
	m_inquiryString = m_strInquiryFunction;
	shared_ptr<vector<string>> pInquiry = make_shared<vector<string>>();
	pInquiry->push_back(m_inquiryString);
	return pInquiry;
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///
//
// tiingo IEX top of book会更新已退市的股票（无意义的数据），不使用这种数据，只更新目前活跃的股票。
//
//
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//
// [
//   {
//     "ticker":"000001",
//     "timestamp" : "2024-09-30T20:00:00+00:00",
//     "lastSaleTimestamp" : "2024-09-30T20:00:00+00:00",
//     "quoteTimestamp" : "2024-09-30T20:00:00+00:00",
//     "open" : 11.62,
//     "high" : 12.3,
//     "low" : 11.56,
//     "mid" : null,
//     "tngoLast" : 12.21,
//     "last" : 12.21,
//     "lastSize" : null,
//     "bidSize" : null,
//     "bidPrice" : null,
//     "askPrice" : null,
//     "askSize" : null,
//     "volume" : 543028360,
//     "prevClose" : 11.42
//   },
//   {
//		 "ticker":"000002",
//		 "timestamp" : "2024-09-30T20:00:00+00:00",
//		 "lastSaleTimestamp" : "2024-09-30T20:00:00+00:00",
//		 "quoteTimestamp" : "2024-09-30T20:00:00+00:00",
//		 "open" : 9.72,
//		 "high" : 9.72,
//		 "low" : 9.27,
//		 "mid" : null,
//		 "tngoLast" : 9.72,
//		 "last" : null,
//		 "lastSize" : null,
//		 "bidSize" : null,
//		 "bidPrice" : null,
//		 "askPrice" : null,
//		 "askSize" : null,
//		 "volume" : 579726570,
//		 "prevClose" : 8.84
//	  }
// ]
//
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
CTiingoIEXTopOfBooksPtr CProductTiingoIEXTopOfBook::Parse(const string& text) {
	auto pvTiingoIEXLastTopOFBook = make_shared<vector<CTiingoIEXTopOfBookPtr>>();

	if (::IsVoidJson(text)) return pvTiingoIEXLastTopOFBook;
	if (IsNoRightToAccess()) return pvTiingoIEXLastTopOFBook;

	try {
		string s1;
		istringstream ss;
		ondemand::parser parser;
		const simdjson::padded_string jsonPadded(text);
		ondemand::document doc = parser.iterate(jsonPadded).value();

		int iCount = 0;
		for (auto item : doc) {
			auto IEXLastTopOFBook = make_shared<CTiingoIEXTopOfBook>();
			CTiingoStock stock;
			auto itemValue = item.value();
			try {
				s1 = simdjsonGetStringView(itemValue, "ticker");
				IEXLastTopOFBook->m_strTicker = s1;
				s1 = simdjsonGetStringView(itemValue, "timestamp");
				istringstream ss1(s1);
				ss1 >> chrono::parse("%FT%T%Ez", IEXLastTopOFBook->m_timeStamp);
				s1 = simdjsonGetStringView(itemValue, "lastSaleTimestamp");
				istringstream ss2(s1);
				ss2 >> chrono::parse("%FT%T%0z", IEXLastTopOFBook->m_lastSale);
				s1 = simdjsonGetStringView(itemValue, "quoteTimestamp");
				istringstream ss3(s1);
				ss3 >> chrono::parse("%FT%T%0z", IEXLastTopOFBook->m_quote);
			} catch (simdjson_error& error) {
				ReportJSonErrorToSystemMessage("Tiingo IEX Top of Book ", error.what());
			}

			IEXLastTopOFBook->m_lHigh = simdjsonGetDouble(itemValue, "high") * stock.GetRatio();
			IEXLastTopOFBook->m_lLow = simdjsonGetDouble(itemValue, "low") * stock.GetRatio();
			IEXLastTopOFBook->m_lLastClose = simdjsonGetDouble(itemValue, "prevClose") * stock.GetRatio();
			IEXLastTopOFBook->m_lOpen = simdjsonGetDouble(itemValue, "open") * stock.GetRatio();
			IEXLastTopOFBook->m_lNew = simdjsonGetDouble(itemValue, "last") * stock.GetRatio();
			if (IEXLastTopOFBook->m_lNew == 0) { // 有时Last项为null，此时需要使用tngoLast项的数据
				IEXLastTopOFBook->m_lNew = simdjsonGetDouble(itemValue, "tngoLast") * stock.GetRatio();
			}
			try {
				IEXLastTopOFBook->m_llVolume = simdjsonGetDouble(itemValue, "volume");
			} catch (simdjson_error& error) {
				ReportJSonErrorToSystemMessage("Tiingo IEX Top of Book ", error.what());
			}

			pvTiingoIEXLastTopOFBook->push_back(IEXLastTopOFBook);
			iCount++;
		}
	} catch (simdjson_error& error) {
		ReportJSonErrorToSystemMessage("Tiingo IEX Top of Book ", error.what());
	}

	return pvTiingoIEXLastTopOFBook;
}

void CProductTiingoIEXTopOfBook::UpdateSystemStatus() {
	gl_pTiingoDataSource->SetUpdateIEXTopOfBook(false);
	gl_systemMessage.PushInformationMessage("Tiingo IEX top of book Updated");
	if (gl_pWorldMarket->IsMarketClosed()) { // 已闭市？
		gl_pTiingoDataSource->SetEndMarketIEXTopOfBookUpdate(true); // 本交易日数据是完整的。
	}
}
