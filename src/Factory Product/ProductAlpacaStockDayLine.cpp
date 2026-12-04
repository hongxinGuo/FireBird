///////////////////////////////////////////////////////////////////////////
///
/// Alpaca股票日线申请接受处理
///
/// 当网络
///
///
///
///
//////////////////////////////////////////////////////////////////////////
#include "pch.h"

#include "ProductAlpacaStockDayLine.h"
#include "AlpacaDataSource.h"
#include "ContainerTiingoStock.h"
#include "TiingoStock.h"
#include "SystemData.h"
#include "SystemMessage.h"
#include "DayLineWebData.h"
#include "ProductTiingoStockDayLine.h"
#include "TiingoCandleLine.h"
#include "TimeConvert.h"
#include "worldMarket.h"

#include <cpr/cpr.h>

#include "ContainerAlpacaStockSymbol.h"
#include "ContainerTiingoSymbol.h"
#include "log.h"

using namespace std;

using std::chrono::time_point_cast;

constexpr int kMaxDaysPerRequest = 10000;

namespace {
	struct Bar {
		std::string timeStamp; // t
		double open; // o
		double high; // h
		double low; // l
		double close; // c
		long volume; // v
		double vwap; // vw
	};

	void from_json(const nlohmann::json& j, Bar& b) {
		j.at("t").get_to(b.timeStamp);
		j.at("o").get_to(b.open);
		j.at("h").get_to(b.high);
		j.at("l").get_to(b.low);
		j.at("c").get_to(b.close);
		j.at("v").get_to(b.volume);
		j.at("vw").get_to(b.vwap);
	}
}

CProductAlpacaStockDayLine::CProductAlpacaStockDayLine() {
	m_strInquiryFunction = "https://data.alpaca.markets/v2/stocks/bars?";

	if (gl_pWorldMarket->GetMarketTime() < chrono::local_seconds{ 16h + 3h }) { // 当日交易结束时间为16:00（美国东部时间），加上3小时的延迟，确保数据已经更新完毕。
		if (gl_pWorldMarket->GetWeekDay() == chrono::Saturday || gl_pWorldMarket->GetWeekDay() == chrono::Sunday) {
			m_currentDayLineEndDate = gl_pWorldMarket->GetCurrentTradeDate(); // 周六和周日使用周五（本交易日）的日期
		}
		else {
			m_currentDayLineEndDate = gl_pWorldMarket->GetLastTradeDate(); //交易日使用前一个交易日的日期
		}
	}
	else { // 当日交易时间已结束
		m_currentDayLineEndDate = gl_pWorldMarket->GetCurrentTradeDate(); // 皆使用本交易日的日期
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// <summary>
/// 
/// </summary>
/// 
/// 使用cpr库，由本函数申请网络数据。注意：此函数只在使用cpr库时才会被调用。
/// 
/// Note: Alpaca的日线数据不提供split信息，故而需要两次申请来确定股票的split信息。第一次申请是获取股票的原始日线数据，第二次申请是获取股票的前向除权数据。
/// 
////////////////////////////////////////////////////////////////////////////////////////////////////////
void CProductAlpacaStockDayLine::InquireData(std::stop_token st) {
	shared_ptr<vector<TiingoDayLine>> pvDayLineWithSplit;
	shared_ptr<vector<TiingoDayLine>> pvDayLine;
	const auto pTiingoStock = gl_pDataContainerTiingoStock->GetStock(m_index);
	auto scStart = time_point_cast<milliseconds>(system_clock::now());

	auto inquireStrings = CreateMessage();
	for (const auto& inquiry : *inquireStrings) {
		m_r = cpr::Get(cpr::Url{ inquiry }, gl_pAlpacaDataSource->GetHeader(),
		               cpr::ProgressCallback([st](cpr::cpr_off_t downloadTotal, cpr::cpr_off_t downloadNow, cpr::cpr_off_t uploadTotal, cpr::cpr_off_t uploadNow, intptr_t userdata) {
			               gl_pAlpacaDataSource->SetDownLoadNow(static_cast<int>(downloadNow));
			               return !st.stop_requested();
		               })
		);

		if (IsWebError()) {
			WebStatusCheck(m_r);
			return;
		}
		pvDayLine = Parse(m_r.text, pTiingoStock->GetSymbol());
	}
	if (m_bInquireSingleStock && pvDayLine->size() > 1) {
		for (size_t i = 1; i < pvDayLine->size(); i++) {
			for (size_t j = 0; j < pvDayLine->at(i).m_dayLine.size(); j++) {
				pvDayLine->at(0).m_dayLine.push_back(pvDayLine->at(i).m_dayLine.at(j));
			}
		}
		pvDayLine->resize(1); // 只保留第一个股票的日线数据，其他股票的日线数据已经被合并到第一个股票的日线数据中。
	}

	auto inquireStringsSplit = CreateMessageWithSplit();
	for (const auto& inquiry : *inquireStringsSplit) {
		m_r = cpr::Get(cpr::Url{ inquiry }, gl_pAlpacaDataSource->GetHeader(),
		               cpr::ProgressCallback([st](cpr::cpr_off_t downloadTotal, cpr::cpr_off_t downloadNow, cpr::cpr_off_t uploadTotal, cpr::cpr_off_t uploadNow, intptr_t userdata) {
			               gl_pAlpacaDataSource->SetDownLoadNow(static_cast<int>(downloadNow));
			               return !st.stop_requested();
		               })
		);

		if (IsWebError()) {
			WebStatusCheck(m_r);
			return;
		}
		pvDayLineWithSplit = Parse(m_r.text, pTiingoStock->GetSymbol());
	}
	if (m_bInquireSingleStock && pvDayLineWithSplit->size() > 1) {
		for (size_t i = 1; i < pvDayLineWithSplit->size(); i++) {
			for (size_t j = 0; j < pvDayLineWithSplit->at(i).m_dayLine.size(); j++) {
				pvDayLineWithSplit->at(0).m_dayLine.push_back(pvDayLineWithSplit->at(i).m_dayLine.at(j));
			}
		}
		pvDayLineWithSplit->resize(1); // 只保留第一个股票的日线数据，其他股票的日线数据已经被合并到第一个股票的日线数据中。
	}

	ABSL_DCHECK(pvDayLineWithSplit->size() == pvDayLine->size());
	for (size_t i = 0; i < pvDayLine->size(); i++) {
		ABSL_DCHECK(pvDayLine->at(i).m_symbol == pvDayLineWithSplit->at(i).m_symbol);
		ABSL_DCHECK(pvDayLine->at(i).m_dayLine.size() == pvDayLineWithSplit->at(i).m_dayLine.size());
	}

	map<string, size_t> mapSymbolIndex;
	for (size_t index = 0; index < pvDayLine->size(); index++) {
		mapSymbolIndex[pvDayLine->at(index).m_symbol] = index;
	}

	for (size_t index = 0; index < pvDayLineWithSplit->size(); index++) {
		auto pos = mapSymbolIndex.at(pvDayLineWithSplit->at(index).m_symbol);
		UpdateOneStockDayLine(pvDayLine->at(pos).m_symbol, pvDayLine->at(pos).m_dayLine, pvDayLineWithSplit->at(pos).m_dayLine);
	}
	time_point<system_clock, milliseconds> scEnd = time_point_cast<milliseconds>(system_clock::now());

#ifdef _DEBUG
	string symbols = " ";
	if (m_vInquiredStockSymbols.size() >= 4) {
		for (size_t i = 0; i < 2; i++) {
			symbols += m_vInquiredStockSymbols.at(i) + ", ";
		}
		symbols += ",,,";
		for (size_t i = m_vInquiredStockSymbols.size() - 2; i < m_vInquiredStockSymbols.size(); i++) {
			symbols += m_vInquiredStockSymbols.at(i) + ", ";
		}
	}
	else {
		for (size_t i = 0; i < m_vInquiredStockSymbols.size(); i++) {
			symbols += m_vInquiredStockSymbols.at(i) + ", ";
		}
	}
	ABSL_DLOG(INFO) << symbols << "  duration: " << scEnd - scStart << " Inquired:  " << m_vInquiredStockSymbols.size() << " Received: " << pvDayLine->size();
#endif
}

void CProductAlpacaStockDayLine::UpdateOneStockDayLine(const string& stockSymbol, vector<CTiingoCandleLine>& vDayLine, vector<CTiingoCandleLine>& vDayLineWithSplit) {
	ABSL_DCHECK(vDayLineWithSplit.size() == vDayLine.size()); //todo: 当申请时间跨越午夜时，此断言可能会失败
	ABSL_DCHECK(gl_pDataContainerTiingoStock->IsSymbol(stockSymbol));
	auto pTiingoStock = gl_pDataContainerTiingoStock->GetStock(stockSymbol);

	std::ranges::sort(vDayLine, [](const CTiingoCandleLine& pData1, const CTiingoCandleLine& pData2) { return pData1.GetDate() < pData2.GetDate(); });
	std::ranges::sort(vDayLineWithSplit, [](const CTiingoCandleLine& pData1, const CTiingoCandleLine& pData2) { return pData1.GetDate() < pData2.GetDate(); });

	if (!vDayLine.empty()) {
		ABSL_DCHECK(vDayLine.at(0).GetDate() == vDayLineWithSplit.at(0).GetDate());
		ABSL_DCHECK(vDayLine.at(vDayLine.size() - 1).GetDate() == vDayLineWithSplit.at(vDayLineWithSplit.size() - 1).GetDate());

		std::ranges::sort(vDayLine, [](const CTiingoCandleLine& a, const CTiingoCandleLine& b) {
			return a.GetDate() < b.GetDate();
		});
		std::ranges::sort(vDayLineWithSplit, [](const CTiingoCandleLine& a, const CTiingoCandleLine& b) {
			return a.GetDate() < b.GetDate();
		});

		CalculateSplitFactor(vDayLine, vDayLineWithSplit);
		long lastClose = 0;
		for (auto& dayLine : vDayLine) {// 使用前日收盘数据作为昨收
			dayLine.SetExchange(pTiingoStock->GetExchange());
			dayLine.SetStockSymbol(pTiingoStock->GetSymbol());
			dayLine.SetLastClose(lastClose);
			lastClose = dayLine.GetClose();
		}
		if ((vDayLine.size() > 1) && pTiingoStock->GetDayLineEndDate() != chrono::local_days{ 1980y / 01 / 01 }) {
			vDayLine.erase(vDayLine.begin()); // 删除重复日线数据
		}
		pTiingoStock->UpdateDayLine(vDayLine);
		pTiingoStock->SetUpdateDayLineDB(true);
		//ABSL_LOG(INFO) << "update tiingo stock dayLine" << pTiingoStock->GetSymbol();
	}
	// 清除当前股票的日线更新标识
	pTiingoStock->SetUpdateDayLine(false);
	pTiingoStock->SetUpdateProfileDB(true);
	if (gl_pDataContainerTiingoNewSymbol->IsSymbol(pTiingoStock->GetSymbol())) { // 新股票？
		gl_pDataContainerTiingoNewSymbol->Delete(pTiingoStock); // 下载完日线数据后，就从Tiingo新代码容器中删除之。
	}
}

void CProductAlpacaStockDayLine::WebStatusCheck(cpr::Response& r) {
	nlohmannJson j;
	string message;
	switch (r.status_code) {
	case 0: // 请求超时，网络连接失败，或者其他网络错误。
		ReportWebError();
		break;
	case 400: // one of request parameters is invalid.See the return message for detail.
		j = nlohmann::json::parse(r.text, nullptr, false);
		message = "Alpaca stock dayLine(parameters is invalid): ";
		message += j.at("message");
		gl_dailyLogger->info("{}", message);
		gl_systemMessage.PushErrorMessage(message);
		break;
	case 401: // Authentication headers are missing or invalid.
		j = nlohmann::json::parse(r.text, nullptr, false);
		message = "Alpaca stock dayLine(authentication failed): ";
		message += j.at("message");
		gl_dailyLogger->info("{}", message);
		gl_systemMessage.PushErrorMessage(message);
		break;
	case 403: // The requested resource is forbidden.{"message":"subscription does not permit querying recent SIP data"}
		j = nlohmann::json::parse(r.text, nullptr, false);
		message = "Alpaca stock dayLine(subscription error): ";
		message += j.at("message");
		gl_dailyLogger->info("{}", message);
		gl_systemMessage.PushErrorMessage(message);
		break;
	case 429: // Too many requests.You hit the rate limit.
		ReportWebError(m_strInquiringSymbol);
		break;
	case 500: // Internal server error.
		ReportWebError(m_strInquiringSymbol);
		break;
	default: // unknown problem
		ReportWebError(m_strInquiringSymbol);
		break;
	}
}

void CProductAlpacaStockDayLine::UpdateSystemStatus() {
	if (!IsWebError()) {
		gl_pAlpacaDataSource->SetDayLineInquired(gl_pAlpacaDataSource->GetDayLineInquired() + m_vInquiredStockSymbols.size());
		ClearUpdateDayLineFlag();
	}
}

void CProductAlpacaStockDayLine::ClearUpdateDayLineFlag() {
	for (const auto& symbol : m_vInquiredStockSymbols) {
		if (gl_pDataContainerTiingoStock->IsSymbol(symbol)) {
			auto pStock = gl_pDataContainerTiingoStock->GetStock(symbol);
			pStock->SetUpdateDayLine(false);
			pStock->SetUpdateProfileDB(true);
		}
	}
}

///////////////////////////////////////////////////////////////////////////////////////////
///
/// Alpaca免费账户的日线提供2016年以来的数据。
/// 对于日线数据，Alpaca的免费账户提供的数据已经足够了，因此不区分免费账户和付费账户的申请参数。
/// 
///
///////////////////////////////////////////////////////////////////////////////////////////
shared_ptr<std::vector<std::string>> CProductAlpacaStockDayLine::CreateMessage() {
	return CreateMessageInternal("&adjustment=raw");
}

shared_ptr<std::vector<std::string>> CProductAlpacaStockDayLine::CreateMessageWithSplit() {
	return CreateMessageInternal("&adjustment=split");
}

shared_ptr<std::vector<std::string>> CProductAlpacaStockDayLine::CreateMessageInternal(const string& paramAdjust) {
	chrono::local_days startDate = GetStartInquireDay(GetIndex());
	int totalDays = std::chrono::duration_cast<std::chrono::days>(m_currentDayLineEndDate - startDate).count();
	if (totalDays >= kMaxDaysPerRequest) {
		m_bInquireSingleStock = true;
		return InquireOneStock(paramAdjust);
	}
	else {
		m_bInquireSingleStock = false;
		return InquireMultipleStocks(paramAdjust);
	}
}

shared_ptr<std::vector<std::string>> CProductAlpacaStockDayLine::InquireOneStock(const string& paramAdjust) {
	shared_ptr<vector<string>> pInquiry = make_shared<vector<string>>();
	const auto pStock = gl_pDataContainerTiingoStock->GetStock(GetIndex());
	chrono::local_days startDate = GetStartInquireDay(GetIndex());
	int totalDays = std::chrono::duration_cast<std::chrono::days>(m_currentDayLineEndDate - startDate).count();
	m_strInquiringSymbol = pStock->GetSymbol();
	int countNumber = totalDays / kMaxDaysPerRequest;
	for (int i = 0; i < countNumber; ++i) {
		string sParam = std::format("symbols={}&timeframe=1D&limit=10000{}&sort=asc&start={:%F}&end={:%F}T16:00:00Z",
		                            m_strInquiringSymbol, paramAdjust, startDate + chrono::days(i * kMaxDaysPerRequest), startDate + chrono::days((i + 1) * kMaxDaysPerRequest - 1)); // Note: 总是多申请一天的日线数据

		m_inquiryString = m_strInquiryFunction + sParam;
		pInquiry->push_back(m_inquiryString);
	}
	string sParam = std::format("symbols={}&timeframe=1D&limit={}{}&sort=asc&start={:%F}&end={:%F}T16:00:00Z",
	                            m_strInquiringSymbol, kMaxDaysPerRequest, paramAdjust, startDate + chrono::days(countNumber * kMaxDaysPerRequest), m_currentDayLineEndDate); // Note: 总是多申请一天的日线数据
	pInquiry->push_back(m_strInquiryFunction + sParam);
	if (!m_mapInquiredStockSymbol.contains(m_strInquiringSymbol)) {
		m_vInquiredStockSymbols.push_back(m_strInquiringSymbol);
		m_mapInquiredStockSymbol[m_strInquiringSymbol] = m_mapInquiredStockSymbol.size();
	}

	return pInquiry;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///
///
/// https://data.alpaca.markets/v2/stocks/bars?/symbol=rig,fsk&timeframe=1D&limits=10000&sort=asc&start=2026-01-01&end=2026-01-01:T16:00:00Z
///
///
///
///
///
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
shared_ptr<std::vector<std::string>> CProductAlpacaStockDayLine::InquireMultipleStocks(const string& paramAdjust) {
	shared_ptr<vector<string>> pInquiry = make_shared<vector<string>>();
	auto pStock = gl_pDataContainerTiingoStock->GetStock(GetIndex());
	chrono::local_days startDate = GetStartInquireDay(GetIndex());
	int stepLength = std::chrono::duration_cast<std::chrono::days>(m_currentDayLineEndDate - startDate).count();
	ABSL_DCHECK(stepLength < kMaxDaysPerRequest);
	string symbols = pStock->GetSymbol();
	m_strInquiringSymbol = pStock->GetSymbol();
	if (!m_mapInquiredStockSymbol.contains(m_strInquiringSymbol)) {
		m_vInquiredStockSymbols.push_back(m_strInquiringSymbol);
		m_mapInquiredStockSymbol[m_strInquiringSymbol] = m_mapInquiredStockSymbol.size();
	}
	int totalInquiryStocks = 1;
	size_t pos = 1;
	while (true) {
		if (GetIndex() + pos >= gl_pDataContainerTiingoStock->Size()) break; // 股票查询完毕
		pStock = gl_pDataContainerTiingoStock->GetStock(GetIndex() + pos);
		if (!pStock->IsUpdateDayLine() || !gl_pDataContainerAlpacaStockSymbol->IsSymbol(pStock->GetSymbol())) { //无需更新或者Alpaca代码集中没有的股票不查询
			pos++;
			continue;
		}
		auto currentStartDay = GetStartInquireDay(GetIndex() + pos);
		int currentDays = std::chrono::duration_cast<std::chrono::days>(m_currentDayLineEndDate - currentStartDay).count();
		ABSL_DCHECK(currentDays > 0);
		if (currentStartDay < startDate) {
			if (currentDays * (totalInquiryStocks + 1) >= kMaxDaysPerRequest) break;
			stepLength = currentDays;
			startDate = currentStartDay;
		}
		else {
			if (stepLength * (totalInquiryStocks + 1) >= kMaxDaysPerRequest) break;
		}

		symbols += ',';
		symbols += pStock->GetSymbol();
		if (!m_mapInquiredStockSymbol.contains(pStock->GetSymbol())) {
			m_vInquiredStockSymbols.push_back(pStock->GetSymbol());
			m_mapInquiredStockSymbol[pStock->GetSymbol()] = m_mapInquiredStockSymbol.size();
		}
		pos++;
		totalInquiryStocks++;
	}
	string sParam = std::format("symbols={}&timeframe=1D&limit={}{}&sort=asc&start={:%F}&end={:%F}T16:00:00Z",
	                            symbols, kMaxDaysPerRequest, paramAdjust, startDate, m_currentDayLineEndDate); // Note:总是多申请一天的日线数据
	pInquiry->push_back(m_strInquiryFunction + sParam);

	return pInquiry;
}

local_days CProductAlpacaStockDayLine::GetStartInquireDay(size_t stockIndex) const {
	const auto pStock = gl_pDataContainerTiingoStock->GetStock(stockIndex);
	chrono::local_days lStartDate{ 1980y / 01 / 01 };
	if (pStock->GetDayLineEndDate() > toLocalDays(19800101)) {
		lStartDate = pStock->GetDayLineEndDate() - chrono::days(needMoreDayLineData_);
	}
	return lStartDate;
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// 
/// {
///	"bars": {
///		"RIG": [
///		{
///			"c": 5.14,
///				"h" : 5.24,
///				"l" : 5.095,
///				"n" : 2736,
///				"o" : 5.195,
///				"t" : "2026-08-03T04:00:00Z", 这里使用的是utc时间。美股的时间要晚于伦敦时间4小时，故是T04:00:00Z
///				"v" : 1398585,
///				"vw" : 5.172631
///		},
///		{
///				"c": 5.22,
///				"h" : 5.28,
///				"l" : 5.045,
///				"n" : 3228,
///				"o" : 5.055,
///				"t" : "2026-08-04T04:00:00Z",
///				"v" : 2681580,
///				"vw" : 5.225845
///		}
///		]
///	},
///		"next_page_token": "UklHfER8MTc4NTkwMjQwMDAwMDAwMDAwMA=="
/// }
/// 
/// Alpaca股票日线申请时，默认只申请一个股票且数量不超过1000个。这种情况下，返回的json数据中只有一个股票的日线数据，且next_page_token字段为null。
///
///
///
///
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
shared_ptr<vector<TiingoDayLine>> CProductAlpacaStockDayLine::Parse(const string& text, const string& stockSymbol) {
	static CTiingoStock stock;
	int ratio = stock.GetRatio();

	auto pvDayLine = make_shared<vector<TiingoDayLine>>();
	TiingoDayLine tiingoDayLine;
	nlohmannJson j = nlohmann::json::parse(text, nullptr, false);
	auto bars_data = j.at("bars").get<std::map<std::string, std::vector<Bar>>>();

	if (!j.at("next_page_token").is_null()) {
		ABSL_DCHECK(false) << stockSymbol;
		gl_dailyWebLogger->info("Alpaca stock {} dayLine Parse parse error: next page not null", stockSymbol);
		return pvDayLine;
	}

	for (const auto& [symbol, bars] : bars_data) {
		tiingoDayLine.m_symbol = symbol;
		for (const auto& bar : bars) {
			CTiingoCandleLine dayLine;
			chrono::sys_seconds utc_tp;
			istringstream ss(bar.timeStamp);
			ss >> chrono::parse("%FT%T%Z", utc_tp);
			chrono::local_time<chrono::milliseconds> local_tp = gl_pWorldMarket->ToLocalTime(utc_tp);
			chrono::local_days localDay = chrono::local_days(chrono::floor<chrono::days>(local_tp));
			dayLine.SetDate(localDay);
			dayLine.SetOpen(bar.open * ratio);
			dayLine.SetHigh(bar.high * ratio);
			dayLine.SetLow(bar.low * ratio);
			dayLine.SetClose(bar.close * ratio);
			dayLine.SetVolume(bar.volume);
			tiingoDayLine.m_dayLine.push_back(dayLine);
		}
		pvDayLine->push_back(tiingoDayLine);
		tiingoDayLine.m_symbol.clear();
		tiingoDayLine.m_dayLine.clear();
	}
	return pvDayLine;
}

void CProductAlpacaStockDayLine::CalculateSplitFactor(vector<CTiingoCandleLine>& vDayLine, vector<CTiingoCandleLine>& vDayLineWithSplit) {
	ABSL_DCHECK(vDayLine.size() == vDayLineWithSplit.size());
	for (size_t i = vDayLine.size() - 1; i > 0; --i) {
		double splitFactor = static_cast<double>(vDayLine[i].GetClose()) / vDayLineWithSplit[i].GetClose();
		if (splitFactor < 0.99 || splitFactor > 1.01) {
			vDayLine[i].SetSplitFactor(splitFactor); // 记录分割因子
			for (size_t j = 0; j <= i; ++j) {
				vDayLineWithSplit[j].SetClose(vDayLineWithSplit[j].GetClose() * splitFactor);
			}
		}
	}
}
