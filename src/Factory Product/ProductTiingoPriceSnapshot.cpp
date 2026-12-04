//////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///
///   Tiingo.com提供的股票快照数据，一次可以申请所有股票。
///   缺省情况下，申请所有股票的当日日线数据，需要使用前日收盘价作为昨收。
///
///
///
///
///
///
///
///
///
///
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#include "pch.h"

#include "WorldMarket.h"
#include "ProductTiingoPriceSnapshot.h"
#include "TiingoCandleLine.h"

#include "ContainerTiingoStock.h"
#include "TiingoStock.h"
#include "ContainerTiingoSymbol.h"
#include "SystemMessage.h"
#include "ContainerTiingoStockDayLine.h"
#include "TiingoDataSource.h"
#include "TimeConvert.h"
#include "cpr/cpr.h"

using namespace std;

#include <simdjson.h>

string CProductTiingoPriceSnapshot::GetDayLineInquiryParam(const string& strSymbol, chrono::local_days lStartDate, chrono::local_days lCurrentDate) {
	string sParam = std::format("{}/prices?&startDate={:%F}&endDate={:%F}", strSymbol, lStartDate, lCurrentDate); // Note: 总是多申请一天的日线数据
	return sParam;
}

CProductTiingoPriceSnapshot::CProductTiingoPriceSnapshot() {
	m_strInquiryFunction = "https://api.tiingo.com/tiingo/daily/prices?";
}

void CProductTiingoPriceSnapshot::InquireData(std::stop_token st) {
	auto inquireStrings = CreateMessage();
	for (const auto& inquiry : *inquireStrings) {
		string s = inquiry + "&token=" + gl_pTiingoDataSource->GetToken();
		m_r = cpr::Get(cpr::Url{ s },
		               cpr::ProgressCallback([st](cpr::cpr_off_t downloadTotal, cpr::cpr_off_t downloadNow, cpr::cpr_off_t uploadTotal, cpr::cpr_off_t uploadNow, intptr_t userdata) {
			               gl_pTiingoDataSource->SetDownLoadNow(static_cast<int>(downloadNow));
			               return !st.stop_requested();
		               })
		);

		CheckWebData(m_r.text);
		if (IsWebError()) {
			WebStatusCheck(m_r);
		}

		const auto pTiingoStock = gl_pDataContainerTiingoStock->GetStock(m_index);
		auto vDayLine = Parse(m_r.text);
		if (!vDayLine.empty()) {
		}
		// 清除tiingo stock的日线更新标识
	}
}

void CProductTiingoPriceSnapshot::WebStatusCheck(cpr::Response& r) {
	switch (r.status_code) {
	case 0:
		ReportWebError();
		break;
	case 403: // forbidden
		m_iReceivedDataStatus = NO_ACCESS_RIGHT_;
		break;
	case 429: // Too Many Requests
		break;
	default:
		ReportWebError(m_strInquiringSymbol);
		break;
	}
}

void CProductTiingoPriceSnapshot::UpdateSystemStatus() {
}

///////////////////////////////////////////////////////////////////////////////////////////
///
/// 即使是免费账户，tiingo日线也能够提供30年以上的数据，故而申请全部数据。
///
///////////////////////////////////////////////////////////////////////////////////////////
shared_ptr<vector<string>> CProductTiingoPriceSnapshot::CreateMessage() {
	const auto pStock = gl_pDataContainerTiingoStock->GetStock(GetIndex());
	chrono::local_days lStartDate{ 1980y / 01 / 01 };
	if (pStock->GetDayLineEndDate() > toLocalDays(19800101)) lStartDate = pStock->GetDayLineEndDate() - chrono::days(needMoreDayLineData_);
	string strParam = GetDayLineInquiryParam(pStock->GetSymbol(), lStartDate, gl_pWorldMarket->GetMarketDate()); // 如果日线从未申请过时，申请完整日线。
	m_strInquiringSymbol = pStock->GetSymbol();

	m_inquiryString = m_strInquiryFunction + strParam;
	shared_ptr<vector<string>> pInquiry = make_shared<vector<string>>();
	pInquiry->push_back(m_inquiryString);
	return pInquiry;
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//
// Tiingo日线格式：
// [{
//		"ticker":"AAPL",
//		"priceData":[
//		{
//			"date":"2019-01-02T00:00:00.000Z",
//			"close" : 157.92,
//			"high" : 158.85,
//			"low" : 154.23,
//			"open" : 154.89,
//			"volume" : 37039737,
//			"adjClose" : 157.92,
//			"adjHigh" : 158.85,
//			"adjLow" : 154.23,
//			"adjOpen" : 154.89,
//			"adjVolume" : 37039737,
//			"divCash" : 0.0,
//			"splitFactor" : 1.0
//			},
//		{
//			"date":"2019-01-03T00:00:00.000Z",
//			"close" : 142.19,
//			"high" : 145.72,
//			"low" : 142.0,
//			"open" : 143.98,
//			"volume" : 91312195,
//			"adjClose" : 142.19,
//			"adjHigh" : 145.72,
//			"adjLow" : 142.0,
//			"adjOpen" : 143.98,
//			"adjVolume" : 91312195,
//			"divCash" : 0.0,
//			"splitFactor" : 1.0
//		}
//		]
//		},
//		{
//		"ticker":"MSFT",
//		"PriceData":[...]
//		}
//	]
//
//
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
std::vector<DailyBar> CProductTiingoPriceSnapshot::Parse(const string& text) { //todo: 使用simdjson解析json数据，提升解析速度
	simdjson::padded_string json_buffer(text);

	simdjson::ondemand::parser parser;
	simdjson::ondemand::document doc;

	std::vector<DailyBar> records;
	// 预分配内存，减少 vector realloc 开销
	records.reserve(150000);

	// 解析 JSON 文本
	auto error = parser.iterate(json_buffer).get(doc);
	if (error) {
		ABSL_LOG(INFO) << "simdjson parse error: " << simdjson::error_message(error);
		return records;
	}

	try {
		// 外层为 Array: [ { "ticker": "AAPL", "priceData": [...] }, ... ]
		for (auto item : doc.get_array()) {
			std::string_view ticker_sv = item["ticker"].get_string();

			// 遍历每个 ticker 内的 priceData 数组
			for (auto bar : item["priceData"].get_array()) {
				DailyBar d;
				d.ticker = ticker_sv;

				// 按需读取所需的字段（按 JSON 中的顺序或索引提取效率最高）
				d.date = std::string_view(bar["date"].get_string());
				d.close = bar["close"].get_double();
				d.open = bar["open"].get_double();
				d.high = bar["high"].get_double();
				d.low = bar["low"].get_double();
				d.volume = bar["volume"].get_int64();

				records.push_back(std::move(d));
			}
		}
	} catch (const simdjson::simdjson_error& e) {
		ABSL_LOG(INFO) << "Exception during iteration: " << e.what();
	}

	return records;
}
