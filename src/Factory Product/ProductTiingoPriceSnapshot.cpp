//////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///
///   Tiingo.com提供的股票快照数据，一次可以申请所有股票。
///   缺省情况下，申请所有股票的当日日线数据，需要使用前日收盘价作为昨收。
///
/// Note:此申请下载的股票代码是小写的，但在数据库中存储的股票代码是大写的，故而在解析时需要将小写的股票代码转换为大写。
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
#include "ContainerTiingoStockDayLine.h"
#include "SystemMessage.h"
#include "TiingoDataSource.h"
#include "TimeConvert.h"
#include "cpr/cpr.h"

using namespace std;

#include <simdjson.h>

CProductTiingoPriceSnapshot::CProductTiingoPriceSnapshot() {
	m_strInquiryFunction = "https://api.tiingo.com/tiingo/daily/prices";
}

void CProductTiingoPriceSnapshot::InquireData(std::stop_token st) {
	m_r = cpr::Get(cpr::Url{ m_strInquiryFunction },
	               CreateHeader(),
	               cpr::ProgressCallback([st](cpr::cpr_off_t downloadTotal, cpr::cpr_off_t downloadNow, cpr::cpr_off_t uploadTotal, cpr::cpr_off_t uploadNow, intptr_t userdata) {
		               gl_pTiingoDataSource->SetDownLoadNow(static_cast<int>(downloadNow));
		               return !st.stop_requested();
	               })
	);

	CheckWebData(m_r.text);
	if (IsWebError()) {
		WebStatusCheck(m_r);
	}

	auto pvDayLine = Parse(m_r.text);
	int iCount = 0;
	if (!pvDayLine->empty()) {
		iCount = UpdateTiingoDayLine(pvDayLine);
	}
	string strMessage = std::format("Tiingo price snapshot data updated, {} records", iCount);
	gl_systemMessage.PushInformationMessage(strMessage);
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
	gl_pTiingoDataSource->SetUpdatePriceSnapshot(false); // 设置不再更新价格快照数据标志
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//
// Tiingo日线格式：
// [
//{
//	"ticker": "000001",
//		"date" : "2026-12-09",
//		"close" : 12.08,
//		"high" : 12.2,
//		"low" : 11.93,
//		"open" : 12.16,
//		"volume" : 131408650,
//		"adjClose" : 12.08,
//		"adjHigh" : 12.2,
//		"adjLow" : 11.93,
//		"adjOpen" : 12.16,
//		"adjVolume" : 131408650,
//		"divCash" : 0.0,
//		"splitFactor" : 1.0
//},
//		{
//				"ticker": "000002",
//				"date" : "2026-12-09",
//				"close" : 3.06,
//				"high" : 3.14,
//				"low" : 2.98,
//				"open" : 3.08,
//				"volume" : 344820920,
//				"adjClose" : 3.06,
//				"adjHigh" : 3.14,
//				"adjLow" : 2.98,
//				"adjOpen" : 3.08,
//				"adjVolume" : 344820920,
//				"divCash" : 0.0,
//				"splitFactor" : 1.0
//		}
// ]
//
//
//
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
shared_ptr<std::vector<DailyBar>> CProductTiingoPriceSnapshot::Parse(const string& text) { //todo: 使用simdjson解析json数据，提升解析速度
	simdjson::padded_string json_buffer(text);

	simdjson::ondemand::parser parser;
	simdjson::ondemand::document doc;

	auto pRecords = std::make_shared<std::vector<DailyBar>>();
	// 预分配内存，减少 vector realloc 开销
	pRecords->reserve(150000);

	// 解析 JSON 文本
	auto error = parser.iterate(json_buffer).get(doc);
	if (error) {
		ABSL_LOG(INFO) << "simdjson parse error: " << simdjson::error_message(error);
		return pRecords;
	}

	try {
		for (auto bar : doc.get_array()) {
			DailyBar d;
			// 按需读取所需的字段（按 JSON 中的顺序或索引提取效率最高）
			string sTicker;
			sTicker = bar["ticker"].get_string();
			d.ticker = ToUpper(sTicker);

			string sDate;
			sDate = bar["date"].get_string();
			istringstream ss(sDate);
			chrono::local_days ld;
			ss >> chrono::parse("%F", ld);
			d.date = ld;
			d.close = bar["close"].get_double();
			d.open = bar["open"].get_double();
			d.high = bar["high"].get_double();
			d.low = bar["low"].get_double();
			d.volume = bar["volume"].get_int64();
			d.dividend = bar["divCash"].get_double();
			d.splitFactor = bar["splitFactor"].get_double();

			chrono::local_days ldPrev = local_days{ chrono::days(0) };
			auto ld2 = gl_pWorldMarket->GetCurrentTradeDate();
			ABSL_DCHECK(ld2 >= d.date);
			if (ldPrev != local_days{ chrono::days(0) }) {
				ABSL_DCHECK(d.date == ldPrev);
			}
			ldPrev = d.date;

			pRecords->push_back(d);
		}
	} catch (const simdjson::simdjson_error& e) {
		ABSL_LOG(INFO) << "Exception during iteration: " << e.what();
	}

	return pRecords;
}

int CProductTiingoPriceSnapshot::UpdateTiingoDayLine(shared_ptr<std::vector<DailyBar>> pDayLines) {
	int iCount = 0;
	int iCount2 = 0;
	for (const auto& bar : *pDayLines) {
		if (gl_pDataContainerTiingoStock->IsSymbol(bar.ticker)) { // 确保股票代码在Tiingo支持的股票列表中
			iCount2++;
			auto pTiingoStock = gl_pDataContainerTiingoStock->GetStock(bar.ticker);
			auto ld = pTiingoStock->GetDayLineEndDate();
			auto ld2 = GetLastTradeDate(bar.date);
			if (pTiingoStock->GetDayLineEndDate() == GetLastTradeDate(bar.date)) { // 如果日线数据已经更新到上一个交易日，则更新
				auto pvDayLine = make_shared<vector<CTiingoCandleLine>>();
				CTiingoCandleLine dayLine;
				dayLine.SetDate(bar.date);
				dayLine.SetOpen(bar.open * pTiingoStock->GetRatio());
				dayLine.SetHigh(bar.high * pTiingoStock->GetRatio());
				dayLine.SetLow(bar.low * pTiingoStock->GetRatio());
				dayLine.SetClose(bar.close * pTiingoStock->GetRatio());
				dayLine.SetVolume(bar.volume);
				dayLine.SetDividend(bar.dividend);
				dayLine.SetSplitFactor(bar.splitFactor);
				dayLine.SetExchange(pTiingoStock->GetExchange());
				dayLine.SetStockSymbol(pTiingoStock->GetSymbol());
				pvDayLine->push_back(dayLine);
				pTiingoStock->UpdateDayLine(pvDayLine);
				pTiingoStock->SetUpdateDayLineDB(true);
				pTiingoStock->SetUpdateDayLine(false);
				pTiingoStock->SetUpdateProfileDB(true);
				iCount++;
			}
		}
		else {
			string str = bar.ticker;
			int i = 0;
		}
	}
	return iCount;
}
