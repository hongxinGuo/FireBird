#include "pch.h"

#include "SystemMessage.h"

#include "ProductSinaRT.h"
#include "ChinaMarket.h"
#include "ChinaStockCodeConverter.h"

#include "JsonParse.h"
#include "SinaRTDataSource.h"
#include "cpr/cpr.h"

using std::make_shared;

CProductSinaRT::CProductSinaRT() {
	m_strInquiryFunction = "https://hq.sinajs.cn/list=";
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
///
///
/// 申请下一批次股票实时数据
/// 如果处于寻找今日活跃股票期间（9:10--9:29, 11:31--12:59),则使用全局股票池
/// 开市时使用今日活跃股票池
///
/// 使用thread pool + coroutine协程并行解析接收到的数据，速度比单线程模式要快一倍以上。
/// Note 8个核心的cpu，并行数只能设置为4个左右，更高的设置并不能缩短执行时间，且导致执行时间延长，原因待查。
///
///
////////////////////////////////////////////////////////////////////////////////////////////////////////////
void CProductSinaRT::InquireData(std::stop_token st) {
	string strStocks = gl_pChinaMarket->GetSinaStockInquiringStr(gl_pSinaRTDataSource->GetInquiringNumber(), gl_pChinaMarket->IsCheckingActiveStock());
	const string_view strSinaStockCode = string_view(strStocks.data(), 8); // 只提取第一个股票代码。新浪代码格式为：sh000001，共八个字符。
	gl_systemMessage.SetStockCodeForInquiringRTData(XferSinaToStandard(strSinaStockCode));

	m_r = cpr::Get(cpr::Url{ m_strInquiryFunction + strStocks },
	               CreateHeader(),
	               cpr::Timeout{ 1000 },       // 1s
	               cpr::ConnectTimeout{ 1000 } // 1s
	);
	gl_pChinaMarket->SetRTDataDownLoadNow(m_r.text.length());
	if (IsWebError()) {
		WebStatusCheck(m_r);
		return;
	}
	if (m_r.text.empty()) return;
	gl_pChinaMarket->IncreaseRTDataCounter();
	ParseSinaRTData(m_r.text); // 使用thread pool + coroutine协程并行解析，速度比单线程模式快一倍以上。
}

void CProductSinaRT::WebStatusCheck(cpr::Response& r) {
	switch (r.status_code) {
	case 0:
#ifdef _DEBUG
		ReportWebError(); // 只在调试模式下报告网络错误0，正式发布版本不报告网络错误。
#endif
		break;
	case 403: // forbidden
		m_iReceivedDataStatus = NO_ACCESS_RIGHT_;
		ReportWebError();
		break;
	default:
		ReportWebError(m_strInquiringSymbol);
		break;
	}
}

void CProductSinaRT::UpdateSystemStatus() {
	// do nothing
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// 当申请新浪数据时未添加报头验证数据（格式为： Referer:https://finance.sina.com.cn），系统返回数据为："Forbidden"。
///
///
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
bool CProductSinaRT::CheckWebData(const string& text) {
	m_eErrorMessageData = ERROR_NO_ERROR_;

	if (text.length() == 9) { // 是字符串"Forbidden"？
		if (text == "Forbidden") {
			m_eErrorMessageData = ERROR_SINA_HEADER_NEEDED_;
		}
	}
	switch (m_eErrorMessageData) {
	case ERROR_SINA_HEADER_NEEDED_:
		ReportErrorNotHandled("inquiry headed needed");
		break;
	case ERROR_NO_ERROR_:
		break;
	default:
		ABSL_DCHECK(0);
		break;
	}
	return m_eErrorMessageData != ERROR_NO_ERROR_;
}
