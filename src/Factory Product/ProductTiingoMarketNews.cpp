//////////////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// Tiingo市场新闻。
///	Note 此信息为premium，使用此信息来判断Tiingo账户类型（免费还是付费）
///
///
///
///////////////////////////////////////////////////////////////////////////////////////////////////////////////
#include "pch.h"

#include "SystemMessage.h"

#include "jsonParse.h"

#include "ProductTiingoMarketNews.h"

#include "TiingoDataSource.h"
#include "TiingoMarketNews.h"

#include "simdjsonGetValue.h"
#include "SystemConfiguration.h"
#include "cpr/cpr.h"

using namespace simdjson;
using std::make_shared;

CProductTiingoMarketNews::CProductTiingoMarketNews() {
	m_strInquiryFunction = "https://api.tiingo.com/tiingo/news?";
}

void CProductTiingoMarketNews::InquireData(std::stop_token st) {
	auto inquireStrings = CreateMessage();
	for (const auto& inquiry : *inquireStrings) {
		if (st.stop_requested()) break;
		string inquireString = inquiry + "&token=" + gl_pTiingoDataSource->GetToken();
		m_r = cpr::Get(cpr::Url{ inquireString },
		               cpr::Timeout{ 60000 },       // 60s
		               cpr::ConnectTimeout{ 60000 },// 60s
		               cpr::ProgressCallback([st](cpr::cpr_off_t downloadTotal, cpr::cpr_off_t downloadNow, cpr::cpr_off_t uploadTotal, cpr::cpr_off_t uploadNow, intptr_t userdata) {
			               gl_pTiingoDataSource->SetDownLoadNow(static_cast<int>(downloadNow));
			               return !st.stop_requested();
		               })
		);

		if (IsWebError()) {
			WebStatusCheck(m_r);
		}

		const auto pvTiingoMarketNews = Parse(m_r.text);
		if (!pvTiingoMarketNews->empty()) {
			for (const auto& pMarketNews : *pvTiingoMarketNews) {
				// do nothing
			}
		}
	}
}

void CProductTiingoMarketNews::WebStatusCheck(cpr::Response& r) {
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

shared_ptr<vector<string>> CProductTiingoMarketNews::CreateMessage() {
	m_strInquiringSymbol = "All";
	m_inquiryString = m_strInquiryFunction;
	shared_ptr<vector<string>> pInquiry = make_shared<vector<string>>();
	pInquiry->push_back(m_inquiryString);
	return pInquiry;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//
// [{
//	"source":"cnbc.com",
//		"crawlDate" : "2019-01-29T22:20:01.696871Z",
//		"description" : "Apple CEO Tim Cook told CNBC that trade tensions between the U.S. and China have improved since late
//		December.",
//		"url" : "https://www.cnbc.com/2019/01/29/apples-ceo-sees-optimism-as-trade-tension-between-us-and-china-lessens.html",
//		"publishedDate" : "2019-01-29T22:17:00Z",
//		"tags" : [
//			"China",
//				"Economic Measures",
//				"Economics",
//				"Markets",
//				"Stock",
//				"Technology",
//				"Tiingo Top",
//				"Trade"
//		] ,
//		"tickers": [
//			"aapl"
//		] ,
//		"id" : 15063835,
//		"title" : "Apple CEO Tim Cook on US-China trade negotiations: 'There is a bit more optimism in the air'"
// }...]
//
//
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
CTiingoMarketNewssPtr CProductTiingoMarketNews::Parse(const string& text) {
	auto pvTiingoMarketNews = make_shared<vector<CTiingoMarketNews>>();
	pvTiingoMarketNews->reserve(1000);

	string s1;
	int year, month, day, hour, minute, second;
	float f;
	if (::IsVoidJson(text)) return pvTiingoMarketNews;
	if (IsNoRightToAccess()) return pvTiingoMarketNews;

	try {
		CTiingoMarketNews marketNews;
		ondemand::parser parser;
		const simdjson::padded_string jsonPadded(text);
		ondemand::document doc = parser.iterate(jsonPadded).value();

		int iCount = 0;
		for (auto item : doc) {
			auto itemValue = item.value();
			s1 = simdjsonGetStringView(itemValue, "source");
			marketNews.m_strSource = s1;
			s1 = simdjsonGetStringView(itemValue, "crawlDate");
			std::istringstream ss(s1);
			std::chrono::sys_time<std::chrono::milliseconds> tp;
			ss >> std::chrono::parse("%FT%T%Z", tp);
			marketNews.m_tpCrawlDate = tp;
			s1 = simdjsonGetStringView(itemValue, "description");
			marketNews.m_strDescription = s1;
			s1 = simdjsonGetStringView(itemValue, "url");
			marketNews.m_strUrl = s1;
			long l = simdjsonGetInt64(itemValue, "id");
			marketNews.m_lId = l;
			s1 = simdjsonGetStringView(itemValue, "title");
			marketNews.m_strTitle = s1;
			s1 = simdjsonGetStringView(itemValue, "publishedDate");

			std::istringstream iss(s1);
			iss >> std::chrono::parse("%FT%T%Z", tp);
			marketNews.m_tpPublishDate = tp;

			//auto jArray = simdjsonGetArray(itemValue, "tickers");
			for (auto value : itemValue["tickers"]) {
				auto s2 = value.get_string().value();
				string s4(s2.data(), s2.length());
				marketNews.m_strTickers = s4;
				break; // 只存储第一个证券代码
			}
			auto array = simdjsonGetArray(itemValue, "tags");
			auto s = array.raw_json().value();
			string sTemp(s.data(), s.length());
			marketNews.m_strTags = sTemp;

			pvTiingoMarketNews->push_back(marketNews);
			iCount++;
		}
	} catch (simdjson_error& error) {
		ReportJSonErrorToSystemMessage("Tiingo market news ", error.what());
	}

	return pvTiingoMarketNews;
}

void CProductTiingoMarketNews::UpdateSystemStatus() {
	if (m_r.status_code != 403 && m_r.status_code != 200) return;

	gl_pTiingoDataSource->SetUpdateMarketNews(false);
	gl_systemMessage.PushInformationMessage("Tiingo market news updated");

	if (IsNoRightToAccess()) { // 免费账户
		gl_systemConfiguration.ChangeTiingoAccountTypeToFree();
		gl_systemMessage.PushStockMarketInformationMessage("free Tiingo account");
		gl_pTiingoDataSource->SetUpdateFinancialState(false); // 不允许申请金融数据
		// Note 02/01/2025后，tiingo.com不再提供全部的IEX盘后数据，放弃使用。
		//gl_pWorldMarket->AddTask(WORLD_MARKET_TIINGO_BUILD_TODAY_STOCK_DAYLINE__, gl_pWorldMarket->GetMarketCloseTime()); //闭市后后执行
	}
	else {
		gl_systemConfiguration.ChangeTiingoAccountTypeToPaid();
		gl_systemMessage.PushStockMarketInformationMessage("Paid Tiingo account");
		gl_pTiingoDataSource->SetUpdateFinancialState(true); // 申请金融数据
	}
}
