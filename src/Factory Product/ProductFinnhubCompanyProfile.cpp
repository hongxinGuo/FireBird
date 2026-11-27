#include "pch.h"

#include "jsonParse.h"
#include "nlohmannJsonGetValue.h"

#include "worldMarket.h"
#include "ContainerFinnhubStock.h"

#include "ProductFinnhubCompanyProfile.h"

#include "FinnhubDataSource.h"
#include "FinnhubStock.h"
#include "cpr/cpr.h"

CProductFinnhubCompanyProfile::CProductFinnhubCompanyProfile() {
	m_strInquiryFunction = "https://finnhub.io/api/v1/stock/profile?symbol=";
}

void CProductFinnhubCompanyProfile::InquireData(std::stop_token st) {
	auto inquireStrings = CreateMessage();
	for (const auto& inquiry : *inquireStrings) {
		if (st.stop_requested()) break;
		string inquireString = inquiry + "&token=" + gl_pFinnhubDataSource->GetToken();
		m_r = cpr::Get(cpr::Url{ inquireString },
		               cpr::ProgressCallback([st](cpr::cpr_off_t downloadTotal, cpr::cpr_off_t downloadNow, cpr::cpr_off_t uploadTotal, cpr::cpr_off_t uploadNow, intptr_t userdata) {
			               gl_pFinnhubDataSource->SetDownLoadNow(static_cast<int>(downloadNow));
			               return !st.stop_requested();
		               })
		);

		if (IsWebError()) {
			WebStatusCheck(m_r);
			return;
		}

		const auto pStock = gl_pDataContainerFinnhubStock->GetItem(m_index);
		pStock->SetUpdateCompanyProfile(false);
		const bool fSucceed = Parse(m_r.text, pStock);
		if (fSucceed || IsVoidJson(m_r.text) || IsNoRightToAccess()) {
			pStock->SetProfileUpdateDate(gl_pWorldMarket->GetMarketDate());
			pStock->SetUpdateProfileDB(true);
		}
	}
}

void CProductFinnhubCompanyProfile::WebStatusCheck(cpr::Response& r) {
	switch (r.status_code) {
	case 0: //
		ReportWebError();
		break;
	case 401: // no right to access
	case 403:
		m_iReceivedDataStatus = NO_ACCESS_RIGHT_;
		CheckInaccessible();
		break;
	default:
		ReportWebError();
		break;
	}
}

void CProductFinnhubCompanyProfile::UpdateSystemStatus() {
}

shared_ptr<vector<string>> CProductFinnhubCompanyProfile::CreateMessage() {
	const auto pStock = gl_pDataContainerFinnhubStock->GetItem(m_index);

	m_strInquiringExchange = pStock->GetExchange();
	m_inquiryString = m_strInquiryFunction + pStock->GetSymbol();
	shared_ptr<vector<string>> pInquiry = make_shared<vector<string>>();
	pInquiry->push_back(m_inquiryString);
	return pInquiry;
}

/// <summary>
/// 高级版的公司简介，需要申请付费账号
/// </summary>
/// {
///  "address": "1 Apple Park Way",
///  "city": "CUPERTINO",
///  "country": "US",
///  "currency": "USD",
///  "cusip": "",
///  "sedol":"2046251",
///  "description": "Apple Inc. is an American multinational technology company headquartered in Cupertino, California, that designs, develops, and sells consumer electronics, computer software, and online services. It is considered one of the Big Four technology companies, alongside Amazon, Google, and Microsoft. The company's hardware products include the iPhone smartphone, the iPad tablet computer, the Mac personal computer, the iPod portable media player, the Apple Watch smartwatch, the Apple TV digital media player, the AirPods wireless earbuds and the HomePod smart speaker. Apple's software includes the macOS, iOS, iPadOS, watchOS, and tvOS operating systems, the iTunes media player, the Safari web browser, the Shazam acoustic fingerprint utility, and the iLife and iWork creativity and productivity suites, as well as professional applications like Final Cut Pro, Logic Pro, and Xcode. Its online services include the iTunes Store, the iOS App Store, Mac App Store, Apple Music, Apple TV+, iMessage, and iCloud. Other services include Apple Store, Genius Bar, AppleCare, Apple Pay, Apple Pay Cash, and Apple Card.",
///  "employeeTotal": "137000",
///  "exchange": "NASDAQ/NMS (GLOBAL MARKET)",
///  "ggroup": "Technology Hardware & Equipment",
///  "gind": "Technology Hardware, Storage & Peripherals",
///  "gsector": "Information Technology",
///  "gsubind": "Technology Hardware, Storage & Peripherals",
///  "ipo": "1980-12-12",
///  "isin": "",
///  "marketCapitalization": 1415993,
///  "naics": "Communications Equipment Manufacturing",
///  "naicsNationalIndustry": "Radio and Television Broadcasting and Wireless Communications Equipment Manufacturing",
///  "naicsSector": "Manufacturing",
///  "naicsSubsector": "Computer and Electronic Product Manufacturing",
///  "name": "Apple Inc",
///  "phone": "14089961010",
///  "shareOutstanding": 4375.47998046875,
///  "state": "CALIFORNIA",
///  "ticker": "AAPL",
///  "weburl": "https://www.apple.com/",
///  "logo": "https://static.finnhub.io/logo/87cb30d8-80df-11ea-8951-00000000092a.png",
///  "finnhubIndustry":"Technology"
///  }
/// <returns></returns>
bool CProductFinnhubCompanyProfile::Parse(const string& text, const CFinnhubStockPtr& pStock) const {
	nlohmannJson js;

	if (!::CreateJsonWithNlohmann(js, text)) return false;
	if (::IsVoidJson(text)) return true;// 无数据
	if (IsNoRightToAccess()) return true; // 无权访问

	try {
		string s;
		double d = 0.0;
		s = jsonGetString(js, "address");
		pStock->SetAddress(s);
		s = jsonGetString(js, "city");
		pStock->SetCity(s);
		s = jsonGetString(js, "country");
		if (!s.empty()) pStock->SetCountry(s);
		s = jsonGetString(js, "currency");
		if (!s.empty()) pStock->SetCurrency(s);
		s = jsonGetString(js, "cusip");
		if (!s.empty()) pStock->SetCusip(s);
		s = jsonGetString(js, "sedol");
		if (!s.empty()) pStock->SetSedol(s);
		s = jsonGetString(js, "description");
		if (!s.empty()) pStock->SetDescription(s);
		s = jsonGetString(js, "exchange");
		//if (!s.empty()) pStock->SetExchangeCode(s.c_str()); // 不使用此项数据
		s = jsonGetString(js, "ggroup");
		if (!s.empty()) pStock->SetGgroup(s);
		s = jsonGetString(js, "gind");
		if (!s.empty()) pStock->SetGind(s);
		s = jsonGetString(js, "gsector");
		if (!s.empty()) pStock->SetGsector(s);
		s = jsonGetString(js, "gsubind");
		if (!s.empty()) pStock->SetGsubind(s);
		s = jsonGetString(js, "ipo");
		if (!s.empty()) pStock->SetIPODate(s);
		s = jsonGetString(js, "isin");
		if (!s.empty()) pStock->SetIsin(s);
		d = jsonGetDouble(js, "marketCapitalization");
		pStock->SetMarketCapitalization(d);

		s = jsonGetString(js, "naics");
		if (!s.empty()) pStock->SetNaics(s);
		s = jsonGetString(js, "naicsNationalIndustry");
		if (!s.empty()) pStock->SetNaicsNationalIndustry(s);
		s = jsonGetString(js, "naicsSector");
		if (!s.empty()) pStock->SetNaicsSector(s);
		s = jsonGetString(js, "naicsSubsector");
		if (!s.empty()) pStock->SetNaicsSubsector(s);
		s = jsonGetString(js, "name");
		if (!s.empty()) pStock->SetName(s);
		s = jsonGetString(js, "phone");
		if (!s.empty()) pStock->SetPhone(s);

		d = jsonGetDouble(js, "shareOutstanding");
		pStock->SetShareOutstanding(d);
		s = jsonGetString(js, "state");
		if (!s.empty()) pStock->SetState(s);
		s = jsonGetString(js, "ticker");
		if (!s.empty()) pStock->SetTicker(s);
		s = jsonGetString(js, "weburl");
		if (!s.empty()) pStock->SetWebURL(s);

		s = jsonGetString(js, "logo");
		if (!s.empty()) pStock->SetLogo(s);
		s = jsonGetString(js, "finnhubIndustry");
		if (!s.empty()) pStock->SetFinnhubIndustry(s);
	} catch (nlohmannJson::exception& e) {
		ReportJSonErrorToSystemMessage("Finnhub Stock Profile ", e.what());
		return false; // 没有公司简介
	}
	return true;
}
