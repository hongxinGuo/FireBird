#include "pch.h"

#include "ProductFinnhub.h"

#include "FinnhubDataSource.h"
#include "InaccessibleSymbol.h"
#include "jsonParse.h"
#include "SystemConfiguration.h"
#include "SystemMessage.h"

using std::make_shared;
using std::exception;

namespace {
	map<string, enum_ErrorMessageData> mapFinnhubErrorMap{
		{ "You don't have access to this resource.", ERROR_FINNHUB_NO_RIGHT_TO_ACCESS_ }, // http status code : 403
		{ "Please use an API key.", ERROR_FINNHUB_MISSING_API_KEY_ },
		{ "API limit reached. Please try again later. Remaining Limit: 0", ERROR_FINNHUB_REACH_MAX_API_LIMIT_ }, // http状态码：200
		{ "", ERROR_FINNHUB_INQUIRE_RATE_TOO_HIGH_ }
	};
}

bool CProductFinnhub::CheckWebData(const string& text) {
	m_eErrorMessageData = ERROR_NO_ERROR_;
	nlohmannJson js;
	CreateJsonWithNlohmann(js, text);

	if (!js.contains("error")) {
		m_eErrorMessageData = ERROR_NO_ERROR_;
		return true;
	}

	string error = js.at("error");
	try {
		m_eErrorMessageData = mapFinnhubErrorMap.at(error);
	} catch (exception&) {
		m_eErrorMessageData = ERROR_FINNHUB_NOT_HANDLED_;
	}

	switch (m_eErrorMessageData) {
	case ERROR_FINNHUB_NO_RIGHT_TO_ACCESS_:// 无权申请
		SetReceivedDataStatus(NO_ACCESS_RIGHT_);
		if (CheckInaccessible()) {
			// 如果系统报告无权查询此类数据, 目前先在软件系统消息中报告
			string s = "No right to access: ";
			s += GetInquiry();
			s += ",  Exchange = ";
			s += GetInquiringExchange();
			gl_systemMessage.PushInnerSystemInformationMessage(s);
		}
		break;
	case ERROR_FINNHUB_MISSING_API_KEY_: // 缺少API key
		gl_systemMessage.PushErrorMessage("finnhub missing API key");
		break;
	case ERROR_FINNHUB_REACH_MAX_API_LIMIT_: // 
	case ERROR_FINNHUB_INQUIRE_RATE_TOO_HIGH_:// 申请频率超高
		// 降低查询频率200ms。
		gl_systemConfiguration.SetWorldMarketFinnhubInquiryTime(gl_systemConfiguration.GetWorldMarketFinnhubInquiryTime().count() + 200);
		break;
	case ERROR_FINNHUB_NOT_HANDLED_: // error not handled
		ReportErrorNotHandled(text);
		break;
	default: // 缺省分支不应该出现
		ReportWebError();
		ABSL_DCHECK(false);
		break;
	}
	return false;
}

///////////////////////////////////////////////////////////////////////////////////////////////
//
// 目前finnhub对其免费账户只提供部分内容数据。为了加速轮询速度，受限制的数据(交易所）将不再申请。
//
//
//////////////////////////////////////////////////////////////////////////////////////////////
void CProductFinnhub::AddInaccessibleSymbol() {
	gl_finnhubInaccessibleExchange.SetUpdateDB(true);
	try { // 存在此申请类型
		const auto pExchange = gl_finnhubInaccessibleExchange.GetInaccessible(m_iInquireType);
		if (!pExchange->HaveSymbol(m_strInquiringExchange)) {	// 新的交易所代码？
			pExchange->AddSymbol(m_strInquiringExchange);
		}
	} catch (std::out_of_range&) {	// 不存在此申请类型？则存储此新类型和该交易所名称
		const auto pNewExchange = make_shared<CInaccessible>();
		pNewExchange->SetFunction(m_iInquireType);
		pNewExchange->SetFunctionString(gl_FinnhubInquiryType.GetInquiryString(m_iInquireType));
		pNewExchange->AddSymbol(m_strInquiringExchange);
		gl_finnhubInaccessibleExchange.SetInaccessible(m_iInquireType, pNewExchange);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////
//
// 目前仅用于测试中。准备删除
//
////////////////////////////////////////////////////////////////////////////////////////////
bool CProductFinnhub::Test_checkAccessRight_(const string& text) {
	if (text == R"({"error":"You don't have access to this resource."})") {
		m_iReceivedDataStatus = NO_ACCESS_RIGHT_;
		return false;
	}
	if (IsNoRightToAccess()) m_iReceivedDataStatus = GOOD_DATA_;
	return true;
}
