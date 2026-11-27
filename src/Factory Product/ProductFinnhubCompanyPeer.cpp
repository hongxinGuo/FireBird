#include "pch.h"

#include "WorldMarket.h"
#include "FinnhubStock.h"
#include "ContainerFinnhubStock.h"

#include "ProductFinnhubCompanyPeer.h"

#include "FinnhubDataSource.h"
#include "jsonParse.h"
#include "cpr/cpr.h"

CProductFinnhubCompanyPeer::CProductFinnhubCompanyPeer() {
	m_strInquiryFunction = "https://finnhub.io/api/v1/stock/peers?symbol=";
}

void CProductFinnhubCompanyPeer::InquireData(std::stop_token st) {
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
		const auto pStock = gl_pDataContainerFinnhubStock->GetItem(m_index);
		const nlohmannJson jsonPeer = Parse(m_r.text);
		pStock->SetPeer(jsonPeer);
	}
}

void CProductFinnhubCompanyPeer::WebStatusCheck(cpr::Response& r) {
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

void CProductFinnhubCompanyPeer::UpdateSystemStatus() {
	if (!IsWebError()) {
		const auto pStock = gl_pDataContainerFinnhubStock->GetItem(m_index);
		pStock->SetPeerUpdateDate(gl_pWorldMarket->GetMarketDate());
		pStock->SetUpdatePeer(false);
		pStock->SetUpdateProfileDB(true);
	}
}

shared_ptr<vector<string>> CProductFinnhubCompanyPeer::CreateMessage() {
	const auto pStock = gl_pDataContainerFinnhubStock->GetItem(m_index);

	m_strInquiringExchange = pStock->GetExchange();
	m_inquiryString = m_strInquiryFunction + pStock->GetSymbol();
	shared_ptr<vector<string>> pInquiry = make_shared<vector<string>>();
	pInquiry->push_back(m_inquiryString);
	return pInquiry;
}

nlohmannJson CProductFinnhubCompanyPeer::Parse(const string& text) {
	nlohmannJson jsonPeer; // 默认的空状态（没有竞争对手)
	nlohmannJson js;

	if (text.empty()) return jsonPeer;
	if (!::CreateJsonWithNlohmann(js, text)) return jsonPeer;
	if (::IsVoidJson(text)) return jsonPeer; // 即使为空，也完成了查询。
	if (IsNoRightToAccess()) return jsonPeer;

	return js;
}
