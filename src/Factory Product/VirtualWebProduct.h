//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// 网络数据的申请，采用Factory-Product模式，各数据对应相应的Product。
/// Product具体完成申请数据的组装，返回的网络数据的解析和存储。
///
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#pragma once
#include <cpr/parameters.h>
#include <cpr/response.h>

using std::shared_ptr;
using std::string;
using std::vector;

class CDayLine;

enum {
	GOOD_DATA_ = 1,
	VOID_DATA_,
	NO_ACCESS_RIGHT_,
};

enum enum_ErrorMessageData {
	ERROR_NO_ERROR_ = 0,
	// finnhub
	ERROR_FINNHUB_NO_RIGHT_TO_ACCESS_,
	ERROR_FINNHUB_MISSING_API_KEY_,
	ERROR_FINNHUB_REACH_MAX_API_LIMIT_,
	ERROR_FINNHUB_INQUIRE_RATE_TOO_HIGH_,
	ERROR_FINNHUB_NOT_HANDLED_,

	// tiingo
	ERROR_TIINGO_FULL_MARKET_SNAPSHOT_AVAILABLE_,
	ERROR_TIINGO_NO_RIGHT_TO_ACCESS_,
	ERROR_TIINGO_MISSING_API_KEY_,
	ERROR_TIINGO_INQUIRE_RATE_TOO_HIGH_,
	ERROR_TIINGO_ADD_ON_PERMISSION_NEEDED_,
	ERROR_TIINGO_FREQUENCY_,
	ERROR_TIINGO_REACH_MAX_SYMBOL_LIMIT_,
	ERROR_TIINGO_REACH_MAX_BANDWIDTH_LIMIT_,
	ERROR_TIINGO_REACH_MAX_API_LIMIT_,
	ERROR_TIINGO_ENDPOINT_ONLY_FOR_US_LISTED_STOCK_,
	ERROR_TIINGO_SYMBOL_NOT_FOUND_,
	INFO_TIINGO_NO_ASSET_FOUND_,
	INFO_TIINGO_MULTIPLE_ACTIVE_TICKERS_FOUND_,
	ERROR_TIINGO_NOT_HANDLED_,

	// sina
	ERROR_SINA_HEADER_NEEDED_, // 
};

[[nodiscard]] bool CompareDayLineDate(const CDayLine& p1, const CDayLine& p2);

class CVirtualWebProduct {
public:
	CVirtualWebProduct() = default; // default do nothing
	// 不允许赋值。
	CVirtualWebProduct(const CVirtualWebProduct&) = delete;
	CVirtualWebProduct& operator=(const CVirtualWebProduct&) = delete;
	CVirtualWebProduct(const CVirtualWebProduct&&) noexcept = delete;
	CVirtualWebProduct& operator=(const CVirtualWebProduct&&) noexcept = delete;
	virtual ~CVirtualWebProduct() = default;

	virtual void InquireData(std::stop_token) { ABSL_DCHECK(false); } // default do nothing
	virtual bool CheckWebData(const string&) { return true; } // 检查接收到的cpr::Response
	virtual void WebStatusCheck(cpr::Response& r); // cpr新接口的网络状态检查
	virtual void UpdateSystemStatus() {} // default do nothing

	virtual cpr::Header CreateHeader() {
		ABSL_DCHECK(false); // 不允许使用默认的CreateHeader()函数，必须在派生类中实现之。
		return cpr::Header{};
	}
	virtual cpr::Cookies CreateCookie() {
		ABSL_DCHECK(false); // 不允许使用默认的CreateCookie()函数，必须在派生类中实现之。
		return cpr::Cookies{};
	}
	virtual cpr::Parameters CreateParameters() {
		ABSL_DCHECK(false); // 不允许使用默认的CreateParameters()函数，必须在派生类中实现之。
		return cpr::Parameters{};
	}
	virtual shared_ptr<vector<string>> CreateMessage() {
		ABSL_DCHECK(false); // 不允许使用默认的CreateMessage()函数，必须在派生类中实现之。
		return make_shared<vector<string>>(vector<string>{ "" });
	}

	virtual void AddInaccessibleSymbol() {} // 检查是否允许申请此类数据（当使用免费账户时，数据源会限制使用其某些功能）

	bool CheckInaccessible();
	bool IsVoidJson(const string& text);

	bool IsVoidData() const noexcept { return m_iReceivedDataStatus == VOID_DATA_; }
	bool IsNoRightToAccess() const noexcept { return m_iReceivedDataStatus == NO_ACCESS_RIGHT_; }
	int GetReceivedDataStatus() const noexcept { return m_iReceivedDataStatus; }
	void SetReceivedDataStatus(int iType) noexcept { m_iReceivedDataStatus = iType; }

	string GetInquiry() const noexcept { return m_inquiryString; }
	string GetInquiryFunction() const noexcept { return m_strInquiryFunction; }
	void SetInquiryFunction(const string& strMessage) noexcept { m_strInquiryFunction = strMessage; }

	auto GetIndex() const noexcept { return m_index; }
	void SetIndex(const size_t lIndex) noexcept { m_index = lIndex; }

	void SetInquiringExchange(const string& exchange) noexcept { m_strInquiringExchange = exchange; }
	string GetInquiringExchange() const noexcept { return m_strInquiringExchange; }
	bool IsUSMarket() const; // 如果是美国市场

	void SetInquiringSymbol(const string& symbol) noexcept { m_strInquiringSymbol = symbol; }
	string GetInquiringSymbol() const noexcept { return m_strInquiringSymbol; }

	void SetInquireType(const int iInquireType) noexcept { m_iInquireType = iInquireType; }
	int GetInquireType() const noexcept { return m_iInquireType; }

	auto GetStatusCode() const noexcept { return m_r.status_code; }
	double GetElapsedTime() const noexcept { return m_r.elapsed; }

	bool SucceedProcessed() const noexcept { return m_bSucceedProcessed; }
	void SetSucceedProcessed(bool flag) noexcept { m_bSucceedProcessed = flag; }

	void ReportWebError(); // 
	void ReportWebError(const string& symbol); // 

	bool IsWebError() const noexcept { return m_r.status_code != 200 || m_r.error.code != cpr::ErrorCode::OK; }
	void SetErrorMessage(enum_ErrorMessageData error) { m_eErrorMessageData = error; }
	enum_ErrorMessageData GetErrorMessage() const noexcept { return m_eErrorMessageData; }

	virtual void ReportErrorNotHandled(const string& sError);

	// 辅助函数：检查字符串中是否包含空格
	static bool HaveSpace(const std::string& str) { return str.find(' ') != std::string::npos; }
	static bool HaveSlash(const std::string& str) { return str.find('/') != std::string::npos; }
	static std::string ToUpper(std::string text) {
		std::ranges::transform(text, text.begin(),
		                       [](unsigned char ch) {
			                       return static_cast<char>(std::toupper(ch));
		                       });
		return text;
	}
	// 测试用
	virtual bool Test_checkAccessRight_(const string&) { return true; }  // todo 不再使用，准备删除之
	void SetStatusCode(int code) noexcept { m_r.status_code = code; }
	void SetErrorCode(cpr::ErrorCode code) noexcept { m_r.error.code = code; }

protected:
	cpr::Response m_r; // 
	string m_strInquiryFunction{};
	string m_inquiryString{};
	string m_strInquiringExchange{ "ALL" }; // 默认是申请所有的交易所数据。
	string m_strInquiringSymbol{}; // 目前查询的证券名称
	size_t m_index{ 0 }; // 当虚处理的product为一聚合时，这个是索引。 预先设置为越界
	int m_iInquireType{ -1 }; // product索引，Finnhub申请的索引，如SYMBOL_LOOKUP_等。 预先设置为越界
	int m_iReceivedDataStatus{ GOOD_DATA_ }; // 1:有效数据；2:void data(只有{}或[]两个数据); 3:没有权利申请
	enum_ErrorMessageData m_eErrorMessageData{ ERROR_NO_ERROR_ };

	bool m_bSucceedProcessed{ false };
};

using CVirtualWebProductPtr = shared_ptr<CVirtualWebProduct>;
