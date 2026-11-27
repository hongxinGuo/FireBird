#include "pch.h"

#include "jsonParse.h"
#include "nlohmannJsonGetValue.h"

#include "WorldMarket.h"
#include "MarketStatus.h"

#include "ProductFinnhubMarketStatus.h"

#include "ContainerStockExchange.h"
#include "FinnhubDataSource.h"
#include "cpr/cpr.h"

using std::make_shared;

CProductFinnhubMarketStatus::CProductFinnhubMarketStatus() {
	m_strInquiryFunction = "https://finnhub.io/api/v1/stock/market-status?exchange=";
}

void CProductFinnhubMarketStatus::InquireData(std::stop_token st) {
	auto inquireStrings = CreateMessage();
	for (const auto& inquiry : *inquireStrings) {
		if (st.stop_requested()) break;
		string inquireString = inquiry + "&token=" + gl_pFinnhubDataSource->GetToken();
		m_r = cpr::Get(cpr::Url{ inquireString },
		               cpr::Timeout{ 60000 },       // 60s
		               cpr::ConnectTimeout{ 60000 }, // 60s
		               cpr::ProgressCallback([st](cpr::cpr_off_t downloadTotal, cpr::cpr_off_t downloadNow, cpr::cpr_off_t uploadTotal, cpr::cpr_off_t uploadNow, intptr_t userdata) {
			               gl_pFinnhubDataSource->SetDownLoadNow(static_cast<int>(downloadNow));
			               return !st.stop_requested();
		               })
		);

		if (IsWebError()) {
			WebStatusCheck(m_r);
			return;
		}
		const auto pvMarketStatus = Parse(m_r.text);
		const auto pExchange = gl_pDataContainerStockExchange->GetItem(m_index);
		pExchange->SetUpdateMarketStatus(false);

		if (!pvMarketStatus->empty()) {
			gl_pWorldMarket->UpdateMarketStatus(pvMarketStatus);
		}
	}
}

void CProductFinnhubMarketStatus::WebStatusCheck(cpr::Response& r) {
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

void CProductFinnhubMarketStatus::UpdateSystemStatus() {
}

shared_ptr<vector<string>> CProductFinnhubMarketStatus::CreateMessage() {
	m_strInquiringExchange = gl_pDataContainerStockExchange->GetItemExchangeCode(m_index);
	m_inquiryString = m_strInquiryFunction + m_strInquiringExchange;

	shared_ptr<vector<string>> pInquiry = make_shared<vector<string>>();
	pInquiry->push_back(m_inquiryString);
	return pInquiry;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////
//
// 网址：https://finnhub.io/docs/api/market-status
//
// {
// "exchange": "US",
// "holiday": null,
// "isOpen" : false,
// "session" : "pre-market",
// "timeZone" : "America/New York",
// "t" : 1697018041
// }
//
/////////////////////////////////////////////////////////////////////////////////////////////////////////
CMarketStatusesPtr CProductFinnhubMarketStatus::Parse(const string& text) {
	auto pvMarketStatus = make_shared<vector<CMarketStatus>>();
	pvMarketStatus->reserve(200);

	string sError;
	nlohmannJson js;

	if (text.empty()) return pvMarketStatus;
	if (!::CreateJsonWithNlohmann(js, text)) return pvMarketStatus;
	if (::IsVoidJson(text)) return pvMarketStatus;

	try {
		CMarketStatus marketStatus;
		string s = jsonGetString(js, "exchange");
		if (!s.empty()) marketStatus.m_strExchange = s;
		s = jsonGetString(js, "holiday");
		if (!s.empty()) marketStatus.m_strHoliday = s;
		marketStatus.m_bOpen = js.at("isOpen");
		s = jsonGetString(js, "session");
		if (!s.empty()) marketStatus.m_strSession = s;
		s = jsonGetString(js, "timezone");
		if (!s.empty()) marketStatus.m_strTimeZone = s;
		marketStatus.m_tt = jsonGetLongLong(js, "t");

		pvMarketStatus->push_back(marketStatus);
	} catch (nlohmannJson::exception& e) {
		ReportJSonErrorToSystemMessage("Finnhub Market Status ", e.what());
		return pvMarketStatus;
	}
	return pvMarketStatus;
}
