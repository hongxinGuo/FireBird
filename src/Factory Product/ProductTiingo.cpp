#include "pch.h"

#include "ProductTiingo.h"

#include "FinnhubInquiryType.h"
#include "TiingoDataSource.h"
#include "InaccessibleSymbol.h"
#include "jsonParse.h"
#include "log.h"
#include "SystemConfiguration.h"
#include "SystemMessage.h"

using std::make_shared;

namespace {
	map<string, enum_ErrorMessageData> mapTiingoErrorMap{
		{ "Full market snapshot available to Power Plan members. Please upgrade at https://api.tiingo.com/pricing", ERROR_TIINGO_FULL_MARKET_SNAPSHOT_AVAILABLE_ }, // http状态码：200
		{ "You have run over your 500 symbol look up for this month. Please upgrade at", ERROR_TIINGO_REACH_MAX_SYMBOL_LIMIT_ }, // http状态码：200
		{ "API limit reached.please try again later.Remaining limit:0", ERROR_TIINGO_REACH_MAX_API_LIMIT_ }, // http状态码：200
		{ "Error: Endpoint only available for US and US-listed Stocks", ERROR_TIINGO_ENDPOINT_ONLY_FOR_US_LISTED_STOCK_ }, // http状态码：400
		{ "Please supply a token", ERROR_TIINGO_MISSING_API_KEY_ }, // http状态码：403
		{ "You do not have permission to access the News API", ERROR_TIINGO_NO_RIGHT_TO_ACCESS_ }, // http状态码：403
		{ "Error: Free and Power plans are limited to the DOW 30. If you would like access to all supported tickers, then please E-mail support@tiingo.com to get the Fundamental Data API added as an add-on service.", ERROR_TIINGO_ADD_ON_PERMISSION_NEEDED_ }, // http状态码：403
		{ "Not found.", ERROR_TIINGO_SYMBOL_NOT_FOUND_ }, // http状态码：404
		{ "Error: resampleFreq must be in 'Min' or 'Hour' only", ERROR_TIINGO_FREQUENCY_ },
		{ "Error: You have run over your monthly bandwidth allocation. Please upgrade at https://api.tiingo.com/pricing to have your limits increased.", ERROR_TIINGO_REACH_MAX_BANDWIDTH_LIMIT_ }, // http状态码：429
		{ "Error:Ticker '600600.SS' not found", ERROR_TIINGO_SYMBOL_NOT_FOUND_ },
		{ "Error: No asset with the given ticker : primaryMic exists - check ticker and mic code.Already attempted to scan the country of the primary Mic submitted, and no symbol within that country exists.", INFO_TIINGO_NO_ASSET_FOUND_ }, // http状态码：404
		{ "Multiple active tickers found for symbol", INFO_TIINGO_MULTIPLE_ACTIVE_TICKERS_FOUND_ },
		{ "", ERROR_TIINGO_INQUIRE_RATE_TOO_HIGH_ }
	};
}

bool CProductTiingo::CheckWebData(const string& text) {
	string s2;
	string str;
	string strView;
	long l;

	m_eErrorMessageData = ERROR_NO_ERROR_;
	// 第一次switch处理非json数据格式的错误
	switch (m_r.status_code) {
	case 200:
		if (gl_systemConfiguration.IsPaidTypeTiingoAccount()) return false; // 付费账户直接返回
		if (text.length() == 137) { // 此项为非json格式数据
			s2 = text.substr(0, 75); // 只使用前75个字符
			if (s2 == "You have run over your 500 symbol look up for this month. Please upgrade at") { 	// 达到代码限制
				gl_systemMessage.PushInnerSystemInformationMessage("Tiingo symbol reach 500");
				gl_errorLogger->warn("{}", s2);
				m_eErrorMessageData = ERROR_TIINGO_REACH_MAX_SYMBOL_LIMIT_;
				return false;
			}
		}
		break;
	case 400: // bad request
		if (text.length() == 62) {
			if (text == R"(["Error: Endpoint only available for US and US-listed Stocks"])") { 	// 非美国股票不提供此项数据
				gl_systemMessage.PushInnerSystemInformationMessage("Error: Endpoint only available for US and US - listed Stocks");
				s2 = strView;
				gl_errorLogger->warn("{}", s2);
				m_eErrorMessageData = ERROR_TIINGO_ENDPOINT_ONLY_FOR_US_LISTED_STOCK_;
				return false;
			}
		}
		break;
	case 403: // Forbidden
		if (text.length() == 34) {
			if (text == R"({"detail":"Please supply a token"})") { 	// 需要令牌
				gl_systemMessage.PushErrorMessage("Tiingo missing API key");
				SetReceivedDataStatus(NO_ACCESS_RIGHT_);
				gl_errorLogger->warn("{}", text);
				m_eErrorMessageData = ERROR_TIINGO_MISSING_API_KEY_;
				return false;
			}
		}
		if (text.length() == 62) {
			if (text == R"({"detail":"You do not have permission to access the News API"})") { 	// 非美国股票不提供此项数据
				gl_systemMessage.PushInnerSystemInformationMessage("Tiingo free account no right to access News API");
				SetReceivedDataStatus(NO_ACCESS_RIGHT_);
				gl_errorLogger->warn("{}", text);
				m_eErrorMessageData = ERROR_TIINGO_NO_RIGHT_TO_ACCESS_;
				return false;
			}
		}
		if (text.length() == 216) {
			if (text == R"({"detail":"Error: Free and Power plans are limited to the DOW 30. If you would like access to all supported tickers, then please E-mail support@tiingo.com to get the Fundamental Data API added as an add-on service."})") { 	// 非美国股票不提供此项数据
				gl_systemMessage.PushInnerSystemInformationMessage("Tiingo Add-on permission needed");
				SetReceivedDataStatus(NO_ACCESS_RIGHT_);
				gl_systemConfiguration.SetTiingoAccountAddOnPaid(false);
				gl_errorLogger->warn("{}", text);
				m_eErrorMessageData = ERROR_TIINGO_ADD_ON_PERMISSION_NEEDED_;
				return false;
			}
		}

		l = std::min(text.length(), static_cast<size_t>(30));
		s2 = text.substr(0, l); //
		str = "Warning: Tiingo no handled ";
		str += s2;
		str += "  " + GetInquiry();
		gl_systemMessage.PushInnerSystemInformationMessage(str);
		gl_errorLogger->warn("{}", str);
		m_eErrorMessageData = ERROR_TIINGO_NOT_HANDLED_;
		return false;
	case 404:
		if (text.substr().starts_with(R"({"detail":"Not found."})") || text.substr().ends_with("not found\"}")) { 	//
			str = "Warning: Tiingo symbol not exist: ";
			str += GetInquiry();
			gl_systemMessage.PushInnerSystemInformationMessage(str);
			gl_errorLogger->warn("{}", str);
			m_eErrorMessageData = ERROR_TIINGO_SYMBOL_NOT_FOUND_;
			AddInaccessibleSymbol();
			SetReceivedDataStatus(NO_ACCESS_RIGHT_);
		}
		else {
			str = "No right to access: " + GetInquiry() + "Error message: "
			+ text.substr(0, 50);
			gl_systemMessage.PushInnerSystemInformationMessage(str);
			gl_errorLogger->warn("{}", str);
			m_eErrorMessageData = ERROR_TIINGO_NO_RIGHT_TO_ACCESS_; // 目前日线数据无申请权利时返回错误代码404。
		}
		return false;
	case 429:
		if (text.length() == 152) {
			if (text == R"({"detail":"Error: You have run over your monthly bandwidth allocation. Please upgrade at https://api.tiingo.com/pricing to have your limits increased."})") { 	//
				str = "Warning: Tiingo run over your monthly bandwidth";
				gl_systemMessage.PushInnerSystemInformationMessage(str);
				gl_errorLogger->warn("{}", str);
				SetReceivedDataStatus(ERROR_TIINGO_REACH_MAX_BANDWIDTH_LIMIT_);
				m_eErrorMessageData = ERROR_TIINGO_REACH_MAX_BANDWIDTH_LIMIT_;
				return false;
			}
		}
		break;
	case 500: // 
		break;
	default:
		l = text.length() > 30 ? 30 : text.length();
		s2 = text.substr(0, l);
		str = "Warning: Tiingo no handled ";
		str += s2;
		str += "  " + GetInquiry();
		gl_systemMessage.PushInnerSystemInformationMessage(str);
		gl_errorLogger->warn("{}", str);
		m_eErrorMessageData = ERROR_TIINGO_NOT_HANDLED_;
		return false;
	}

	nlohmannJson js;
	if (!CreateJsonWithNlohmann(js, text)) { // 非json制式，不应该出现。
		m_eErrorMessageData = ERROR_NO_ERROR_;
		return false; // 暂时返回正确
	}

	try {
		string_view sView;
		size_t iStringViewLength;
		long long statusCode;
		string error = js.at("detail");
		int i;
		try {
			m_eErrorMessageData = mapTiingoErrorMap.at(error);
		} catch (std::exception&) {
			m_eErrorMessageData = ERROR_TIINGO_NOT_HANDLED_;
		}

		string s;
		switch (m_eErrorMessageData) {
		case ERROR_TIINGO_NO_RIGHT_TO_ACCESS_:// 无权申请
			SetReceivedDataStatus(NO_ACCESS_RIGHT_);
			if (CheckInaccessible()) {
				// 如果系统报告无权查询此类数据, 目前先在软件系统消息中报告
				s = "No right to access: ";
				s += GetInquiry();
				s += ",  Exchange = ";
				s += GetInquiringExchange();
				gl_systemMessage.PushInnerSystemInformationMessage(s);
			}
			break;
		case ERROR_TIINGO_ADD_ON_PERMISSION_NEEDED_: // Add-on permission needed
			SetReceivedDataStatus(NO_ACCESS_RIGHT_);
			// 如果系统报告无权查询此类数据, 目前先在软件系统消息中报告
			s = "No right to access: ";
			s += GetInquiry();
			s += ",  Exchange = ";
			s += GetInquiringExchange();
			gl_systemMessage.PushInnerSystemInformationMessage(s);
			break;
		case ERROR_TIINGO_MISSING_API_KEY_: // 缺少API key
			gl_systemMessage.PushErrorMessage("Tiingo missing API key");
			SetReceivedDataStatus(NO_ACCESS_RIGHT_);
			break;
		case ERROR_TIINGO_REACH_MAX_BANDWIDTH_LIMIT_: // 用尽了每月数据使用量 HTTP status code: 429
			ABSL_DCHECK(m_r.status_code == 429);
			gl_systemMessage.PushErrorMessage("Tiingo run over monthly bandwidth allocation");
			SetReceivedDataStatus(ERROR_TIINGO_REACH_MAX_BANDWIDTH_LIMIT_);
			break;
		case ERROR_TIINGO_INQUIRE_RATE_TOO_HIGH_:// 申请频率超高
			// 降低查询频率200ms。
			// todo 这里最好只向系统报告频率超出，由系统决定如何修正。
			i = gl_systemConfiguration.GetWorldMarketTiingoInquiryTime().count();
			gl_systemConfiguration.SetWorldMarketTiingoInquiryTime(i + 200);
			break;
		case ERROR_TIINGO_SYMBOL_NOT_FOUND_:
			AddInaccessibleSymbol();
			SetReceivedDataStatus(NO_ACCESS_RIGHT_);
			gl_systemMessage.PushInnerSystemInformationMessage("Tiingo symbol not exist");
			break;
		case ERROR_TIINGO_NOT_HANDLED_: // error not handled
			if (text.length() > 50) iStringViewLength = 50;
			else iStringViewLength = text.length();
			sView = text.substr(0, iStringViewLength);
			s2 = sView;
			statusCode = m_r.status_code;
			gl_errorLogger->warn("TiingoDataSource Error status not handled http status code = {} message = {}", statusCode, s2);
			ReportErrorNotHandled(error);
			break;
		default: // 缺省情况不应该出现
			ABSL_DCHECK(false);
			break;
		}
	} catch (nlohmannJson::exception&) { // no error. do nothing
		m_eErrorMessageData = ERROR_NO_ERROR_;
	}
	if (m_eErrorMessageData == ERROR_NO_ERROR_) { return true; }
	else { return false; }
}

///////////////////////////////////////////////////////////////////////////////////////////////
//
// 目前finnhub对其免费账户只提供部分内容数据。为了加速轮询速度，受限制的数据(交易所）将不再申请。
//
//
//////////////////////////////////////////////////////////////////////////////////////////////
void CProductTiingo::AddInaccessibleSymbol() {
	gl_tiingoInaccessibleStock.SetUpdateDB(true);
	try { // 存在此申请类型
		const auto pStock = gl_tiingoInaccessibleStock.GetInaccessible(m_iInquireType);
		if (!pStock->HaveSymbol(m_strInquiringSymbol)) {	// 新的证券代码？
			pStock->AddSymbol(m_strInquiringSymbol);
		}
	} catch (std::out_of_range&) {	// 不存在此申请类型？则存储此新类型和该证券名称
		const auto pNewInaccessibleSymbol = make_shared<CInaccessible>();
		pNewInaccessibleSymbol->SetFunction(m_iInquireType);
		pNewInaccessibleSymbol->SetFunctionString(gl_FinnhubInquiryType.GetInquiryString(m_iInquireType));
		pNewInaccessibleSymbol->AddSymbol(m_strInquiringSymbol);
		gl_tiingoInaccessibleStock.SetInaccessible(m_iInquireType, pNewInaccessibleSymbol);
	}
}

bool CProductTiingo::Test_checkAccessRight_(const string& text) {
	if (gl_pTiingoDataSource->GetWebErrorCode() == 404) { // 404 error
		m_iReceivedDataStatus = NO_ACCESS_RIGHT_;
		return false;
	}
	if (m_iReceivedDataStatus == NO_ACCESS_RIGHT_) m_iReceivedDataStatus = GOOD_DATA_;
	return true;
}
