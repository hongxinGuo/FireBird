#include "pch.h"

#include "jsonParse.h"
#include "nlohmannJsonGetValue.h"
#include "WorldMarket.h"
#include "ProductTiingoStockDayLine.h"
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

string CProductTiingoStockDayLine::GetDayLineInquiryParam(const string& strSymbol, chrono::local_days lStartDate, chrono::local_days lCurrentDate) {
	string sParam = std::format("{}/prices?&startDate={:%F}&endDate={:%F}", strSymbol, lStartDate, lCurrentDate); // Note: 总是多申请一天的日线数据
	return sParam;
}

CProductTiingoStockDayLine::CProductTiingoStockDayLine() {
	m_strInquiryFunction = "https://api.tiingo.com/tiingo/daily/";
}

void CProductTiingoStockDayLine::InquireData(std::stop_token st) {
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

		const auto pTiingoStock = gl_pDataContainerTiingoStock->GetStock(m_index);
		auto pvDayLine = Parse(m_r.text);
		if (!pvDayLine->empty()) {
			long lastClose = 0;
			for (auto& dayLine : *pvDayLine) {// 使用前日收盘数据作为昨收
				dayLine.SetExchange(pTiingoStock->GetExchange());
				dayLine.SetStockSymbol(pTiingoStock->GetSymbol());
				dayLine.SetLastClose(lastClose);
				lastClose = dayLine.GetClose();
			}
			if ((pvDayLine->size() > 1) && pTiingoStock->GetDayLineEndDate() != chrono::local_days{ 1980y / 01 / 01 }) {
				pvDayLine->erase(pvDayLine->begin()); // 删除重复日线数据
			}
			pTiingoStock->UpdateDayLine(pvDayLine);
			pTiingoStock->SetUpdateDayLineDB(true);
			pvDayLine = nullptr;
		}
		// 清除tiingo stock的日线更新标识
		pTiingoStock->SetUpdateDayLine(false);
		pTiingoStock->SetUpdateProfileDB(true);
		if (gl_pDataContainerTiingoNewSymbol->IsSymbol(pTiingoStock->GetSymbol())) { // 新股票？
			gl_pDataContainerTiingoNewSymbol->Delete(pTiingoStock); // 下载完日线数据后，就从Tiingo新代码容器中删除之。
		}
	}
}

void CProductTiingoStockDayLine::WebStatusCheck(cpr::Response& r) {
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

void CProductTiingoStockDayLine::UpdateSystemStatus() {
}

///////////////////////////////////////////////////////////////////////////////////////////
///
/// 即使是免费账户，tiingo日线也能够提供30年以上的数据，故而申请全部数据。
///
///////////////////////////////////////////////////////////////////////////////////////////
shared_ptr<vector<string>> CProductTiingoStockDayLine::CreateMessage() {
	const auto pStock = gl_pDataContainerTiingoStock->GetStock(GetIndex());
	ABSL_DCHECK(pStock->IsActive()); // 活跃股票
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
//	"date":"2019-01-02T00:00:00.000Z",
//		"close" : 157.92,
//		"high" : 158.85,
//		"low" : 154.23,
//		"open" : 154.89,
//		"volume" : 37039737,
//		"adjClose" : 157.92,
//		"adjHigh" : 158.85,
//		"adjLow" : 154.23,
//		"adjOpen" : 154.89,
//		"adjVolume" : 37039737,
//		"divCash" : 0.0,
//		"splitFactor" : 1.0
// },
//	{
//		"date":"2019-01-03T00:00:00.000Z",
//		"close" : 142.19,
//		"high" : 145.72,
//		"low" : 142.0,
//		"open" : 143.98,
//		"volume" : 91312195,
//		"adjClose" : 142.19,
//		"adjHigh" : 145.72,
//		"adjLow" : 142.0,
//		"adjOpen" : 143.98,
//		"adjVolume" : 91312195,
//		"divCash" : 0.0,
//		"splitFactor" : 1.0
//	}
// ]
//
// 如果没有股票600600.SS日线数据，则返回：{"detail":"Error:Ticker '600600.SS' not found"}
//
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
CTiingoCandleLinesPtr CProductTiingoStockDayLine::Parse(const string& text) {
	auto pvDayLine = make_shared<vector<CTiingoCandleLine>>();
	pvDayLine->reserve(3000); // 预先分配7500个元素的空间，避免频繁扩容。Tiingo日线数据最多有几十年，每年250个交易日，1000个元素足够了。

	string s;
	nlohmannJson js;

	if (text.empty()) return pvDayLine;
	if (!::CreateJsonWithNlohmann(js, text)) return pvDayLine;
	if (::IsVoidJson(text)) return pvDayLine;
	if (IsNoRightToAccess()) return pvDayLine;

	try {
		s = js.at("detail"); // 是否有报错信息
		string strMessage = "Tiingo stock dayLine ";
		strMessage += s;
		gl_systemMessage.PushErrorMessage(strMessage); // 报告错误信息
		return pvDayLine;
	} catch (nlohmannJson::exception&) {
		// 正确， do nothing，继续执行
	}
	try {
		for (auto it = js.begin(); it != js.end(); ++it) {
			CTiingoStock stock;
			CTiingoCandleLine dayLine;
			//pDayLine->SetExchange("US"); // 所有的Tiingo证券皆为美国市场。
			s = jsonGetString(it, "date");
			istringstream ss(s);
			chrono::sys_time<chrono::milliseconds> tp;
			ss >> chrono::parse("%FT%T%Z", tp);
			chrono::year_month_day ymd = chrono::year_month_day{ chrono::floor<chrono::days>(tp) };
			dayLine.SetDate(ymd);
			double dTemp = jsonGetDouble(it, "close");
			dayLine.SetClose(dTemp * stock.GetRatio());
			dTemp = jsonGetDouble(it, "high");
			dayLine.SetHigh(dTemp * stock.GetRatio());
			dTemp = jsonGetDouble(it, "low");
			dayLine.SetLow(dTemp * stock.GetRatio());
			dTemp = jsonGetDouble(it, "open");
			dayLine.SetOpen(dTemp * stock.GetRatio());
			long lTemp = jsonGetLong(it, "volume");
			dTemp = jsonGetDouble(it, "divCash");
			dayLine.SetDividend(dTemp);
			dTemp = jsonGetDouble(it, "splitFactor");
			dayLine.SetSplitFactor(dTemp);
			dayLine.SetVolume(lTemp);
			pvDayLine->push_back(dayLine);
			dayLine.Reset(); //Note 需要重置对象，以免下次循环时，之前的数据还在，导致数据错误。
		}
	} catch (nlohmannJson::exception& e) {
		string str3 = text.substr(0, 120);
		ReportJSonErrorToSystemMessage("Tiingo Stock DayLine " + str3, e.what());
		return pvDayLine; // 数据解析出错的话，则放弃。
	}
	std::ranges::sort(*pvDayLine, [](const CTiingoCandleLine& pData1, const CTiingoCandleLine& pData2) { return pData1.GetDate() < pData2.GetDate(); }); // 以日期早晚顺序排列。

	return pvDayLine;
}
