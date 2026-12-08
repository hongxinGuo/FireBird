#include "pch.h"

#include "ProductTengxunRT.h"

#include "ChinaMarket.h"
#include "ContainerChinaStock.h"
#include "JsonParse.h"
#include "TengxunRTDataSource.h"
#include "cpr/cpr.h"

using std::make_shared;

CProductTengxunRT::CProductTengxunRT() {
	m_lCurrentStockPosition = 0;
	m_strInquiryFunction = "http://qt.gtimg.cn/q=";
}

void CProductTengxunRT::InquireData(std::stop_token st) {
	const string strStocks = gl_pDataContainerChinaStock->GetNextTengxunStockInquiringMiddleStr(gl_pTengxunRTDataSource->GetInquiringNumber()); // 使用活跃股票池
	m_r = cpr::Get(cpr::Url{ m_strInquiryFunction + strStocks },
	               CreateHeader(),
	               cpr::Timeout{ 6000 },       // 6s
	               cpr::ConnectTimeout{ 6000 }, // 6s
	               cpr::ProgressCallback([st](cpr::cpr_off_t downLoadTotal, cpr::cpr_off_t downLoadNow, cpr::cpr_off_t, cpr::cpr_off_t, intptr_t) {
		               gl_pChinaMarket->SetRTDataDownLoadNow(static_cast<int>(downLoadNow));
		               return !st.stop_requested();
	               })
	);

	if (IsWebError()) {
		WebStatusCheck(m_r);
		return;
	}
	gl_pChinaMarket->IncreaseRTDataCounter();
	ParseTengxunRTData(m_r.text); // 使用thread pool + coroutine协程并行解析，速度比单线程模式快一倍以上。
}

void CProductTengxunRT::WebStatusCheck(cpr::Response& r) {
	string s;
	switch (r.status_code) {
	case 0:
		ReportWebError();
		break;
	case 302: //redirected, not an error
		break;
	case 401:
	case 403: // forbidden
		m_iReceivedDataStatus = NO_ACCESS_RIGHT_;
		ReportWebError(m_strInquiringSymbol);
		break;
	default:
		ReportWebError(m_strInquiringSymbol);
		break;
	}
}

void CProductTengxunRT::UpdateSystemStatus() {
}
