#include "pch.h"

#include "jsonParse.h"
#include "nlohmannJsonGetValue.h"

#include "ProductFinnhubForexSymbol.h"

#include "ContainerFinnhubForexExchange.h"
#include "containerFinnhubForexSymbol.h"
#include "FinnhubDataSource.h"
#include "FinnhubForex.h"
#include "cpr/cpr.h"

using std::make_shared;

CProductFinnhubForexSymbol::CProductFinnhubForexSymbol() {
	m_strInquiryFunction = "https://finnhub.io/api/v1/forex/symbol?";
}

void CProductFinnhubForexSymbol::InquireData(std::stop_token st) {
	m_strInquiryFunction += "exchange=" + gl_pDataContainerFinnhubForexExchange->GetItem(m_index) + "&token=" + gl_pFinnhubDataSource->GetToken();
	//m_strInquiryFunction += "&token=" + gl_pFinnhubDataSource->GetToken();
	m_r = cpr::Get(cpr::Url{ m_strInquiryFunction },
	               cpr::Timeout{ 60000 },       // 60s
	               cpr::ConnectTimeout{ 60000 }, // 60s
	               //cpr::Parameters{ { "exchange", gl_pDataContainerFinnhubForexExchange->GetItem(m_index) } },
	               cpr::ProgressCallback([st](cpr::cpr_off_t downloadTotal, cpr::cpr_off_t downloadNow, cpr::cpr_off_t uploadTotal, cpr::cpr_off_t uploadNow, intptr_t userdata) {
		               gl_pFinnhubDataSource->SetDownLoadNow(static_cast<int>(downloadNow));
		               return !st.stop_requested();
	               })
	);

	if (IsWebError()) {
		WebStatusCheck(m_r);
		return;
	}

	const auto pvForexSymbol = Parse(m_r.text);
	if (pvForexSymbol->empty()) return;
	for (const auto& pSymbol : *pvForexSymbol) {
		if (!gl_pDataFinnhubForexSymbol->IsSymbol(pSymbol->GetSymbol())) {
			pSymbol->SetExchange(gl_pDataContainerFinnhubForexExchange->GetItem(m_index));
			gl_pDataFinnhubForexSymbol->Add(pSymbol);
		}
	}
}

void CProductFinnhubForexSymbol::WebStatusCheck(cpr::Response& r) {
	switch (r.status_code) {
	case 0:
		ReportWebError();
		break;
	case 401: // no right to access
	case 403: // forbidden
		m_iReceivedDataStatus = NO_ACCESS_RIGHT_;
		CheckInaccessible();
		break;
	default:
		ReportWebError();
		break;
	}
}

void CProductFinnhubForexSymbol::UpdateSystemStatus() {
}

shared_ptr<vector<string>> CProductFinnhubForexSymbol::CreateMessage() {
	m_strInquiringExchange = gl_pDataContainerFinnhubForexExchange->GetItem(m_index);
	m_inquiryString = m_strInquiryFunction + m_strInquiringExchange;
	shared_ptr<vector<string>> pInquiry = make_shared<vector<string>>();
	pInquiry->push_back(m_inquiryString);
	return pInquiry;
}

CForexSymbolsPtr CProductFinnhubForexSymbol::Parse(const string& text) {
	auto pvForexSymbol = make_shared<vector<CForexSymbolPtr>>();
	CForexSymbolPtr pSymbol = nullptr;
	string sError;
	nlohmannJson js;

	if (text.empty()) return pvForexSymbol;
	if (!::CreateJsonWithNlohmann(js, text)) return pvForexSymbol;
	if (::IsVoidJson(text)) return pvForexSymbol;

	try {
		for (auto it = js.begin(); it != js.end(); ++it) {
			pSymbol = make_shared<CFinnhubForex>();
			string s = jsonGetString(it, "description");
			if (!s.empty()) pSymbol->SetDescription(s);
			s = jsonGetString(it, "displaySymbol");
			pSymbol->SetDisplaySymbol(s);
			s = jsonGetString(it, "symbol");
			pSymbol->SetSymbol(s);
			pvForexSymbol->push_back(pSymbol);
		}
	} catch (nlohmannJson::exception& e) {
		ReportJSonErrorToSystemMessage("Finnhub Forex Symbol ", e.what());
	}

	return pvForexSymbol;
}
