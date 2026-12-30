#include "pch.h"

#include <random>

#include "ChinaMarket.h"
#include "ChinaStock.h"
#include "ChinaStockCodeConverter.h"
#include "ProductEastmoneyDayLine.h"
#include "ContainerChinaStock.h"
#include "DayLine.h"

#include "EastmoneyDayLineDataSource.h"
#include "JsonParse.h"
#include "DayLineWebData.h"

#include "SystemData.h"
#include "cpr/cpr.h"

#include "simdjson.h"
#include "SystemMessage.h"
#include "TimeConvert.h"

using namespace simdjson;

using std::make_shared;

static inline vector<string> UAList{
	"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36",
	"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/130.0.0.0 Safari/537.36",

	"Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36",
	"Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/130.0.0.0 Safari/537.36",

	"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36 Edg/131.0.0.0",
	"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/130.0.0.0 Safari/537.36 Edg/130.0.0.0",

	"Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:122.0) Gecko/20100101 Firefox/122.0",
	"Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:132.0) Gecko/20100101 Firefox/132.0",
	"Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:131.0) Gecko/20100101 Firefox/131.0"

};

static inline vector<cpr::Header> HeaderList{
	cpr::Header{
		{ "Host", "push2his.eastmoney.com" },
		{ "Referer", "https://quote.eastmoney.com" },
		{ "User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36" },
		{ "Sec-CH-UA", R"("Google Chrome";v="131", "Chromium";v="131", "Not_A Brand";v="24")" },
		{ "Sec-CH-UA-Mobile", "?0" },
		{ "Sec-CH-UA-Platform", R"("Windows")" },
		{ "Sec-Fetch-Dest", "empty" },
		{ "Sec-Fetch-Mode", "cors" },
		{ "Sec-Fetch-Site", "same-site" },
		{ "Accept", "*/*" },
		{ "Accept-Language", "zh-CN,zh;q=0.9,en;q=0.8" },
		{ "Accept-Encoding", "gzip, deflate" },
		{ "Connection", "keep_alive" }
	},
	cpr::Header{
		{ "Host", "push2his.eastmoney.com" },
		{ "Referer", "https://quote.eastmoney.com" },
		{ "User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/130.0.0.0 Safari/537.36" },
		{ "Sec-CH-UA", R"("Google Chrome";v="131", "Chromium";v="130", "Not_A Brand";v="24")" },
		{ "Sec-CH-UA-Mobile", "?0" },
		{ "Sec-CH-UA-Platform", R"("Windows")" },
		{ "Sec-Fetch-Dest", "empty" },
		{ "Sec-Fetch-Mode", "cors" },
		{ "Sec-Fetch-Site", "same-site" },
		{ "Accept", "*/*" },
		{ "Accept-Language", "zh-CN,zh;q=0.9,en;q=0.8" },
		{ "Accept-Encoding", "gzip, deflate" },
		{ "Connection", "keep_alive" }
	},
	cpr::Header{
		{ "Host", "push2his.eastmoney.com" },
		{ "Referer", "https://quote.eastmoney.com" },
		{ "User-Agent", "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36" },
		{ "Sec-CH-UA", R"("Google Chrome";v="131", "Chromium";v="131", "Not_A Brand";v="24")" },
		{ "Sec-CH-UA-Mobile", "?0" },
		{ "Sec-CH-UA-Platform", R"("macOS")" },
		{ "Sec-Fetch-Dest", "empty" },
		{ "Sec-Fetch-Mode", "cors" },
		{ "Sec-Fetch-Site", "same-site" },
		{ "Accept", "*/*" },
		{ "Accept-Language", "zh-CN,zh;q=0.9,en;q=0.8" },
		{ "Accept-Encoding", "gzip, deflate" },
		{ "Connection", "keep_alive" }
	},
	cpr::Header{
		{ "Host", "push2his.eastmoney.com" },
		{ "Referer", "https://quote.eastmoney.com" },
		{ "User-Agent", "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/130.0.0.0 Safari/537.36" },
		{ "Sec-CH-UA", R"("Google Chrome";v="130", "Chromium";v="130", "Not_A Brand";v="24")" },
		{ "Sec-CH-UA-Mobile", "?0" },
		{ "Sec-CH-UA-Platform", R"("macOS")" },
		{ "Sec-Fetch-Dest", "empty" },
		{ "Sec-Fetch-Mode", "cors" },
		{ "Sec-Fetch-Site", "same-site" },
		{ "Accept", "*/*" },
		{ "Accept-Language", "zh-CN,zh;q=0.9,en;q=0.8" },
		{ "Accept-Encoding", "gzip, deflate" },
		{ "Connection", "keep_alive" }
	},
	cpr::Header{
		{ "Host", "push2his.eastmoney.com" },
		{ "Referer", "https://quote.eastmoney.com" },
		{ "User-Agent", "Mozilla / 5.0 (Windows NT 10.0; Win64; x64) AppleWebKit / 537.36 (KHTML, like Gecko) Chrome / 131.0.0.0 Safari / 537.36 Edg / 131.0.0.0" },
		{ "Sec-CH-UA", R"("Microsoft Edge";v="131", "Chromium";v="131", "Not_A Brand";v="24")" },
		{ "Sec-CH-UA-Mobile", "?0" },
		{ "Sec-CH-UA-Platform", R"("Windows")" },
		{ "Sec-Fetch-Dest", "empty" },
		{ "Sec-Fetch-Mode", "cors" },
		{ "Sec-Fetch-Site", "same-site" },
		{ "Accept", "*/*" },
		{ "Accept-Language", "zh-CN,zh;q=0.9,en;q=0.8" },
		{ "Accept-Encoding", "gzip, deflate" },
		{ "Connection", "keep_alive" }
	},
	cpr::Header{
		{ "Host", "push2his.eastmoney.com" },
		{ "Referer", "https://quote.eastmoney.com" },
		{ "User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/130.0.0.0 Safari/537.36 Edg/130.0.0.0" },
		{ "Sec-CH-UA", R"("Microsoft Edge";v="130", "Chromium";v="130", "Not_A Brand";v="24")" },
		{ "Sec-CH-UA-Mobile", "?0" },
		{ "Sec-CH-UA-Platform", R"("Windows")" },
		{ "Sec-Fetch-Dest", "empty" },
		{ "Sec-Fetch-Mode", "cors" },
		{ "Sec-Fetch-Site", "same-site" },
		{ "Accept", "*/*" },
		{ "Accept-Language", "zh-CN,zh;q=0.9,en;q=0.8" },
		{ "Accept-Encoding", "gzip, deflate" },
		{ "Connection", "keep_alive" }
	},
	cpr::Header{
		{ "Host", "push2his.eastmoney.com" },
		{ "Referer", "https://quote.eastmoney.com" },
		{ "User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:122.0) Gecko/20100101 Firefox/122.0" },
		{ "Accept", "*/*" },
		{ "Accept-Language", "zh-CN,zh;q=0.9,en;q=0.8" },
		{ "Accept-Encoding", "gzip, deflate" },
		{ "Connection", "keep_alive" }
	},
	cpr::Header{
		{ "Host", "push2his.eastmoney.com" },
		{ "Referer", "https://quote.eastmoney.com" },
		{ "User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:132.0) Gecko/20100101 Firefox/132.0" },
		{ "Accept", "*/*" },
		{ "Accept-Language", "zh-CN,zh;q=0.9,en;q=0.8" },
		{ "Accept-Encoding", "gzip, deflate" },
		{ "Connection", "keep_alive" }
	},
	cpr::Header{
		{ "Host", "push2his.eastmoney.com" },
		{ "Referer", "https://quote.eastmoney.com" },
		{ "User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:131.0) Gecko/20100101 Firefox/131.0" },
		{ "Accept", "*/*" },
		{ "Accept-Language", "zh-CN,zh;q=0.9,en;q=0.8" },
		{ "Accept-Encoding", "gzip, deflate" },
		{ "Connection", "keep_alive" }
	}
};

// Helper: parse one 东方财富 Kline line like:
// "2024-12-31,6.29,6.18,6.32,6.17,483794,313479921.00,2.38,-1.75,-0.11,0.59"
static bool ParseEastmoneyKlineLine(const std::string& line, CDayLine& outDayLine, long& lLastClose) {
	// split by comma (fast, minimal dependencies)
	std::vector<std::string_view> parts;
	parts.reserve(12);
	size_t start = 0;
	while (start < line.size()) {
		auto pos = line.find(',', start);
		if (pos == std::string::npos) {
			parts.emplace_back(line.data() + start, line.size() - start);
			break;
		}
		parts.emplace_back(line.data() + start, pos - start);
		start = pos + 1;
	}
	if (parts.size() < 7) return false; // minimal required fields

	// 0: date (YYYY-MM-DD)
	{
		std::string tmp(parts[0]);
		std::istringstream ss(tmp);
		local_days ld;
		ss >> parse("%F", ld);
		outDayLine.SetDate(ld);
	}

	// Field mapping based on sample:
	// 1: close, 2: open, 3: high, 4: low, 5: volume, 6: turnover/amount
	// Prices in Eastmoney sample use 2 decimal digits -> use Str2Long(..., 2)
	try {
		outDayLine.SetOpen(Str2Long(parts[1], 3));
		const long lClose = Str2Long(parts[2], 3);
		outDayLine.SetClose(lClose);
		lLastClose = lClose;
		outDayLine.SetHigh(Str2Long(parts[3], 3));
		outDayLine.SetLow(Str2Long(parts[4], 3));
		// volume: use string form so existing SetVolume(string) (parsing) can handle formats
		outDayLine.SetVolume(Str2Long(parts[5], 2));
		// amount / turnover: keep as string -> SetAmount(string) will convert
		outDayLine.SetAmount(Str2Long(parts[6], 2));
	} catch (...) {
		return false;
	}
	return true;
}

CProductEastmoneyDayLine::CProductEastmoneyDayLine() {
	m_strInquiryFunction = "https://push2his.eastmoney.com/api/qt/stock/kline/get";
}

void CProductEastmoneyDayLine::InquireData(std::stop_token st) {
	m_r = cpr::Get(cpr::Url{ m_strInquiryFunction },
	               CreateHeader(),
	               CreateParameters(),
	               CreateCookie(),
	               cpr::Timeout{ 5000 },       // 5s
	               cpr::ConnectTimeout{ 5000 }, // 5s
	               cpr::ProgressCallback([st](cpr::cpr_off_t downLoadTotal, cpr::cpr_off_t downLoadNow, cpr::cpr_off_t, cpr::cpr_off_t, intptr_t) {
		               gl_pChinaMarket->SetDayLineDataDownLoadNow(static_cast<int>(downLoadNow));
		               return !st.stop_requested();
	               })
	);

	if (IsWebError()) {
		gl_pEastmoneyDayLineDataSource->SetHTTPStatusCode(m_r.status_code);
		gl_pEastmoneyDayLineDataSource->SuspendTime();
		WebStatusCheck(m_r);
		return;
	}

	auto pDayLineData = make_shared<CDayLineWebData>();
	const string strSymbol = gl_pDataContainerChinaStock->GetStock(m_index)->GetSymbol();
	ABSL_DCHECK(gl_pDataContainerChinaStock->IsSymbol(strSymbol));

	const shared_ptr<vector<CDayLine>> pvDayLine = Parse(m_r.text, strSymbol);
	if (pvDayLine->empty()) return; // 如果没有日线，则不处理
	std::ranges::sort(*pvDayLine, [](const CDayLine& pData1, const CDayLine& pData2) { return pData1.GetDate() < pData2.GetDate(); });
	for (auto& dayLine : *pvDayLine) {
		dayLine.SetStockSymbol(strSymbol);
		pDayLineData->AppendDayLine(dayLine);
	}
	pDayLineData->SetStockCode(strSymbol);
	gl_qDayLine.enqueue(pDayLineData);
}

bool CProductEastmoneyDayLine::CheckWebData(const string& text) {
	m_eErrorMessageData = ERROR_NO_ERROR_;

	return m_eErrorMessageData != ERROR_NO_ERROR_;
}

void CProductEastmoneyDayLine::WebStatusCheck(cpr::Response& r) {
	switch (r.status_code) {
	case 0:
		ReportWebError();
		gl_systemMessage.PushErrorMessage("EastMoney dayLine Server refused");
		break;
	case 403: // forbidden
		m_iReceivedDataStatus = NO_ACCESS_RIGHT_;
		break;
	default:
		ReportWebError(m_strInquiringSymbol);
		break;
	}
}

void CProductEastmoneyDayLine::UpdateSystemStatus() {
	if (IsWebError()) {
		gl_pEastmoneyDayLineDataSource->SetHTTPStatusCode(m_r.status_code);
		gl_pEastmoneyDayLineDataSource->SuspendTime();
		return;
	}
	gl_pEastmoneyDayLineDataSource->ResetSuspendTime();
	CChinaStockPtr pStock = gl_pDataContainerChinaStock->GetStock(GetIndex());
	pStock->SetUpdateDayLine(false);
}

cpr::Header CProductEastmoneyDayLine::CreateHeader() {
	std::random_device r;
	std::default_random_engine e1(r());
	std::uniform_int_distribution<int> uniform_dist(0, HeaderList.size() - 1);
	int mean = uniform_dist(e1);
	return HeaderList.at(mean);
}

std::string generate_qp_b_id() {
	thread_local std::mt19937_64 rng(std::random_device{}());
	const uint64_t high = rng();
	const uint64_t low = rng();
	char buffer[33];
	std::snprintf(buffer, sizeof(buffer), "%016llx%016llx", static_cast<unsigned long long>(high), static_cast<unsigned long long>(low));
	return std::string(buffer, 32);
}

cpr::Cookies CProductEastmoneyDayLine::CreateCookie() {
	return cpr::Cookies{
		{ "qgqp_b_id", generate_qp_b_id() },
		{ "st_asi", "delete" },
		{ "st_inapp", "0" }
	};
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// 
/// 东方财富日线的申请格式为：https://push2his.eastmoney.com/api/qt/stock/kline/get?secid=market.stockCode&fields1=f1,f2,f3,f4,f5,f6
///     &fields2=f51,f52,f53,f54,f55,f56,f57,f58,f59,f60,f61&&fqt=1&&lmt=number
/// https://push2his.eastmoney.com/api/qt/stock/kline/get?secid=1.688688&fields1=f1,f2,f3,f4,f5,f6
/// &fields2=f51,f52,f53,f54,f55,f56,f57,f58,f59,f60,f61&klt=101&fqt=1&end=20261206&lmt=20000
/// 
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// 
cpr::Parameters CProductEastmoneyDayLine::CreateParameters() {
	CChinaStockPtr pStock = gl_pDataContainerChinaStock->GetStock(GetIndex());
	local_days lStartDate = GetPrevDay(pStock->GetDayLineEndDate()); // 东方财富日线没有提供昨收盘信息，故而多申请一天数据来更新昨收盘。
	const local_days lCurrentDate = gl_pChinaMarket->GetMarketDate();
	int differDays = (lCurrentDate - lStartDate).count();
	const string strStockCode = XferStandardToEastmoney(pStock->GetSymbol());
	string sLength;
	if (differDays < 400) {
		sLength = std::format("{:d}", differDays);
	}
	else {
		sLength = "20000";
	}
	string sEndDate = toFormattedDateString(lCurrentDate);

	return cpr::Parameters{
		{ "secid", strStockCode },
		{ "fields1", "f1,f2,f3,f4,f5,f6" },
		{ "fields2", "f51,f52,f53,f54,f55,f56,f57,f58,f59,f60,f61" },
		{ "klt", "101" },
		{ "fqt", "1" },
		{ "end", sEndDate },
		{ "lmt", sLength }
	};
}

shared_ptr<vector<string>> CProductEastmoneyDayLine::CreateMessage() {
	shared_ptr<vector<string>> pInquiry = make_shared<vector<string>>();
	pInquiry->push_back(m_strInquiryFunction);
	return pInquiry;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// {
///	"rc": 0,
///	"rt": 17,
///	"svr": 183641822,
///	"lt": 1,
///	"full": 0,
///	"dlmkts": "",
///	"dsc": "0",
///	"data": {
///		"code": "601872",
///			"market": 1,
///			"name": "招商轮船",
///			"decimal": 2,
///			"dktotal": 4621,
///			"preKPrice": 6.08,
///			"klines": [
///				"2024-12-18,6.11,6.18,6.28,6.10,842743,542829495.00,2.96,1.64,0.10,1.03",
///				"2024-12-19,6.15,6.09,6.16,6.03,528781,333859220.00,2.10,-1.46,-0.09,0.65",
///				"2024-12-20,6.08,5.97,6.10,5.97,701931,437784952.00,2.13,-1.97,-0.12,0.86",
///				"2024-12-23,5.95,6.06,6.08,5.95,675187,423018527.00,2.18,1.51,0.09,0.83",
///				"2024-12-24,6.04,6.30,6.34,6.03,1129216,727525144.00,5.12,3.96,0.24,1.39",
///				"2024-12-25,6.30,6.26,6.36,6.24,456611,296825401.00,1.90,-0.63,-0.04,0.56",
///				"2024-12-26,6.26,6.19,6.26,6.15,374180,239964964.00,1.76,-1.12,-0.07,0.46",
///				"2024-12-27,6.16,6.24,6.25,6.16,371161,239139229.00,1.45,0.81,0.05,0.46",
///				"2024-12-30,6.24,6.29,6.31,6.23,377719,245904544.00,1.28,0.80,0.05,0.46",
///				"2024-12-31,6.29,6.18,6.32,6.17,483794,313479921.00,2.38,-1.75,-0.11,0.59"
///			]
///	 }
/// }
///
///
///
/// 
///////////////////////////////////////////////////////////////////////////////////////////////////////
CDayLinesPtr CProductEastmoneyDayLine::Parse(const string& svData, const string& strStockCode) {
	auto pvDayLine = make_shared<vector<CDayLine>>();
	pvDayLine->reserve(2000);

	try {
		long lLastClose = 0;
		ondemand::parser parser;
		ondemand::document doc;

		//const padded_string_view jsonPaddedView(svData, svData.length()); // Note 此时的svData带有长度为SIMDJSON_PADDING长度的后缀
		//doc = parser.iterate(jsonPaddedView).value();
		const padded_string jsonPadded(svData);
		doc = parser.iterate(jsonPadded).value();
		int rc = doc["rc"].get_int32().value();
		if (rc != 0) return pvDayLine;
		auto a1 = doc["data"];
		auto a3 = a1["klines"];
		auto a4 = a3.get_array();
		auto dayArray = a4.value();
		for (auto dayLine : dayArray) {
			CDayLine dayLine2;
			dayLine2.SetStockSymbol(strStockCode);
			dayLine2.SetLastClose(lLastClose);
			string s = std::string(dayLine.get_string().value());
			if (ParseEastmoneyKlineLine(s, dayLine2, lLastClose)) {
				pvDayLine->push_back(dayLine2);
			}
		}
	} catch (nlohmannJson::exception&) {
		return pvDayLine;
	}
	return pvDayLine;
}
