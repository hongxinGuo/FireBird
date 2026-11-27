#include "pch.h"

#include"SystemMessage.h"

#include"jsonParse.h"
#include"nlohmannJsonGetValue.h"

#include"TiingoCrypto.h"
#include "ProductTiingoCryptoSymbol.h"

#include "ContainerTiingoCryptoSymbol.h"
#include "SystemConfiguration.h"
#include "TiingoDataSource.h"
#include "WorldMarket.h"
#include"cpr/cpr.h"

using namespace std;

CProductTiingoCryptoSymbol::CProductTiingoCryptoSymbol() {
	m_strInquiryFunction = "https://api.tiingo.com/tiingo/crypto?";
}

void CProductTiingoCryptoSymbol::InquireData(std::stop_token st) {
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
			return;
		}
		const auto pvTiingoCrypto = Parse(m_r.text);
		if (!pvTiingoCrypto->empty()) {
			for (auto& tiingoCrypto : *pvTiingoCrypto) {
				if (!gl_pDataContainerTiingoCryptoSymbol->IsSymbol(tiingoCrypto->GetSymbol())) {
					tiingoCrypto->SetUpdateProfileDB(true);
					gl_pDataContainerTiingoCryptoSymbol->Add(tiingoCrypto);
				}
			}
		}
	}
}

void CProductTiingoCryptoSymbol::WebStatusCheck(cpr::Response& r) {
	switch (r.status_code) {
	case 0:
		ReportWebError();
		break;
	case 302: //redirected, not an error
		break;
	case 401:
	case 403: // forbidden
		m_iReceivedDataStatus = NO_ACCESS_RIGHT_;
		CheckInaccessible();
		break;
	default:
		ReportWebError();
		break;
	}
}

shared_ptr<vector<string>> CProductTiingoCryptoSymbol::CreateMessage() {
	m_strInquiringSymbol = "All";
	m_inquiryString = m_strInquiryFunction;
	shared_ptr<vector<string>> pInquiry = make_shared<vector<string>>();
	pInquiry->push_back(m_inquiryString);
	return pInquiry;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//
// https://api.tiingo.com/documentation/crypto
// 格式：
// [
// {
//	"quoteCurrency" : "btc",
//	"name" : "CureCoin (CURE/BTC)",
//	"ticker":"curebtc",
//	"baseCurrency" : "cure"
// },
// {
//	"quoteCurrency": "ust",
//	"name" : "KSM (KSM/UST)",
//	"ticker" : "ksmust",
//	"baseCurrency" : "ksm"
// }
// ]
//
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
CTiingoCryptosPtr CProductTiingoCryptoSymbol::Parse(const string& text) {
	auto pvTiingoCrypto = make_shared<vector<CTiingoCryptoPtr>>();
	CTiingoCryptoPtr pTiingoCrypto = nullptr;
	nlohmannJson js;

	if (text.empty()) return pvTiingoCrypto;
	if (!::CreateJsonWithNlohmann(js, text)) return pvTiingoCrypto;
	if (::IsVoidJson(text)) return pvTiingoCrypto;

	try {
		int iCount = 0;
		for (auto it = js.begin(); it != js.end(); ++it) {
			pTiingoCrypto = make_shared<CTiingoCrypto>();
			string s = jsonGetString(it, "ticker");
			pTiingoCrypto->SetSymbol(s);
			s = jsonGetString(it, "name");
			if (!s.empty()) pTiingoCrypto->m_strName = s;
			s = jsonGetString(it, "baseCurrency");
			if (!s.empty()) pTiingoCrypto->m_strBaseCurrency = s;
			s = jsonGetString(it, "quoteCurrency");
			pTiingoCrypto->m_strQuoteCurrency = s;

			pTiingoCrypto->SetUpdateProfileDB(true); // 所有申请到的股票，皆当成新股票对待，需要存入数据库。
			pvTiingoCrypto->push_back(pTiingoCrypto);
			iCount++;
		}
	} catch (nlohmannJson::exception& e) {
		if (pTiingoCrypto != nullptr) ReportJSonErrorToSystemMessage("Tiingo crypto symbol " + pTiingoCrypto->GetSymbol(), e.what());
	}

	return pvTiingoCrypto;
}
void CProductTiingoCryptoSymbol::UpdateSystemStatus() {
	gl_pTiingoDataSource->SetUpdateCryptoSymbol(false);
	gl_systemConfiguration.SetTiingoCryptoSymbolUpdateDate(gl_pWorldMarket->GetMarketDate());
	gl_systemMessage.PushInformationMessage("Tiingo crypto symbol updated");
}
