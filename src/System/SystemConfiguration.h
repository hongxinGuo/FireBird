//////////////////////////////////////////////////////////////////////////////////////////////////////
//
// 所有的全局参数皆位于此文件中，用于系统配置。
//
// 存储方式使用json格式，存储于文件SystemConfiguration.json中。
//
// 使用Nlohmann的JSON库来解析之，实现序列化和反序列化。
//
// todo 准备使用simdjson来装载json数据，nlohmann-json只用于存储json数据。
//
//////////////////////////////////////////////////////////////////////////////////////////////////////
#pragma once

#include "nlohmann/json_fwd.hpp"
using nlohmannJson = nlohmann::ordered_json; // 按照顺序输出json，必须使用此ordered_json,以保证解析后的数据与解析前的顺序一致。

using std::shared_ptr;
using std::string;
using std::chrono::microseconds;
using std::chrono::milliseconds;
using std::chrono::local_days;
using std::chrono::local_seconds;
using std::chrono::hours;
using std::chrono::minutes;
using std::chrono::seconds;
using std::literals::chrono_literals::operator ""y;
using std::literals::chrono_literals::operator ""d;
using std::literals::chrono_literals::operator ""h;
using std::literals::chrono_literals::operator ""min;
using std::literals::chrono_literals::operator ""s;

constexpr local_days K_WORLD_MARKET_DAYLINE_START_ = local_days{ 1970y / 01 / 01 }; //Note: 此常量是time_point
constexpr local_days K_MARKET_DAYLINE_END_ = local_days{ 2999y / 12 / 31 }; //Note: 此常量是time_point
constexpr local_days K_CHINA_MARKET_DAYLINE_START_ = local_days{ 1990y / 01 / 01 }; //Note: 此常量是time_point
constexpr hours K_WORLD_MARKET_DAYLINE_INQUIRE_TIME_ = 19h; //Note: 此常量是duration
constexpr minutes K_CHINA_MARKET_DAYLINE_INQUIRE_TIME_ = 9h + 30min; //Note: 此常量是duration

enum EChinaMarketDataSourceServer : int {
	SinaRealTime_ = 0,
	TengxunRealTime_ = 1,
};

class CSystemConfiguration final {
public:
	CSystemConfiguration();
	// 只能有一个实例,不允许赋值。
	CSystemConfiguration(const CSystemConfiguration&) = delete;
	CSystemConfiguration& operator=(const CSystemConfiguration&) = delete;
	CSystemConfiguration(const CSystemConfiguration&&) noexcept = delete;
	CSystemConfiguration& operator=(const CSystemConfiguration&&) noexcept = delete;
	~CSystemConfiguration();

	void UpdateDB();
	bool LoadDB();
	void SaveDB();
	void Update(shared_ptr<nlohmannJson> pJsonData);
	void UpdateJsonData(shared_ptr<nlohmannJson> pJsonData);

	void ChangeFinnhubAccountTypeToFree();
	void ChangeFinnhubAccountTypeToPaid();
	bool IsPaidTypeFinnhubAccount() const noexcept { return m_bFinnhubAccountFeePaid; }

	void SetConfigurationFileDirectory(const string& fileDirectory) { m_strDirectory = fileDirectory; }
	[[nodiscard]] string GetConfigurationFileDirectory() { return m_strDirectory; }
	void SetDefaultFileName(const string& fileName) { m_strFileName = fileName; }
	[[nodiscard]] string GetDefaultFileName() { return m_strFileName; }
	[[nodiscard]] string GetConfigurationFileDirectoryAndName() const { return m_strDirectory + m_strFileName; }

	// 环境配置
	int GetDisplayPropertyPage() const noexcept { return m_iDisplayPropertyPage; }
	void SetDisplayPropertyPage(int page) noexcept { m_iDisplayPropertyPage = page; }

	// 获取系统配置参数
	int GetLogLevel() const noexcept { return m_iLogLevel; }
	void SetLogLevel(int level) noexcept { m_iLogLevel = level; }
	[[nodiscard]] bool IsDebugMode() const noexcept { return m_bDebugMode; }
	void SetDebugMode(const bool bFlag) noexcept { m_bDebugMode = bFlag; }
	[[nodiscard]] bool IsReloadSystem() const noexcept { return m_bReloadSystem; }
	void SetReloadSystem(const bool bFlag) noexcept { m_bReloadSystem = bFlag; }
	[[nodiscard]] string GetDatabaseAccountName() noexcept { return m_strDatabaseAccountName; }
	void SetDatabaseAccountName(const string& strAccountName) noexcept { m_strDatabaseAccountName = strAccountName; }
	[[nodiscard]] string GetDatabaseAccountPassword() noexcept { return m_strDatabaseAccountPassword; }
	void SetDatabaseAccountPassword(const string& strPassword) noexcept { m_strDatabaseAccountPassword = strPassword; }

	[[nodiscard]] int GetBackgroundThreadPermittedNumber() const noexcept { return m_iBackgroundThreadPermittedNumber; }

	// china market
	[[nodiscard]] EChinaMarketDataSourceServer GetChinaMarketRealtimeServer() const noexcept { return m_iChinaMarketRealtimeServer; }
	void UsingSinaRealtimeServer();
	void UsingTengxunRealtimeServer();

	void SetChinaMarketRealtimeServer(const EChinaMarketDataSourceServer iChinaMarketRealtimeServer) noexcept {
		m_iChinaMarketRealtimeServer = iChinaMarketRealtimeServer;
		m_fUpdateDB = true;
	}

	[[nodiscard]] auto GetChinaMarketRTDataInquiryTime() const noexcept { return m_chinaMarketRTDataInquiryTime; }
	void SetChinaMarketRTDataInquiryTime(const int iChinaMarketRTDataInquiryTime) noexcept {
		m_chinaMarketRTDataInquiryTime = milliseconds(iChinaMarketRTDataInquiryTime);
		m_fUpdateDB = true;
	}

	bool InquireChinaStockDayLineFirstUsingTengxunServer() const noexcept { return m_bInquireChinaStockDayLineFirstUsingTengxunServer; }

	// World market
	local_seconds GetWorldMarketResettingTime() const noexcept { return m_lsMarketResettingTime; }
	[[nodiscard]] string GetFinnhubToken() noexcept { return m_strFinnhubToken; }
	void SetFinnhubToken(const string& s) noexcept { m_strFinnhubToken = s; }
	[[nodiscard]] auto GetWorldMarketFinnhubInquiryTime() const noexcept { return m_worldMarketFinnhubInquiryTime; } // 单位为毫秒
	void SetWorldMarketFinnhubInquiryTime(const int iWorldMarketFinnhubInquiryTime) noexcept {
		m_worldMarketFinnhubInquiryTime = milliseconds(iWorldMarketFinnhubInquiryTime);
		m_fUpdateDB = true;
	}
	[[nodiscard]] auto GetWorldMarketTiingoInquiryTime() const noexcept { return m_worldMarketTiingoInquiryTime; }
	void SetWorldMarketTiingoInquiryTime(const int iWorldMarketTiingoInquiryTime) noexcept {
		m_worldMarketTiingoInquiryTime = milliseconds(iWorldMarketTiingoInquiryTime);
		m_fUpdateDB = true;
	}
	[[nodiscard]] auto GetWorldMarketAlphaVantageInquiryTime() const noexcept { return m_worldMarketAlphaVantageInquiryTime; }
	void SetWorldMarketAlphaVantageInquiryTime(const int iWorldMarketAlphaVantageInquiryTime) noexcept {
		m_worldMarketAlphaVantageInquiryTime = milliseconds(iWorldMarketAlphaVantageInquiryTime);
		m_fUpdateDB = true;
	}
	[[nodiscard]] auto GetWorldMarketAlpacaInquiryTime() const noexcept { return m_worldMarketAlpacaInquiryTime; }
	void SetWorldMarketAlpacaInquiryTime(const int iWorldMarketAlpacaInquiryTime) noexcept {
		m_worldMarketAlpacaInquiryTime = milliseconds(iWorldMarketAlpacaInquiryTime);
		m_fUpdateDB = true;
	}

	[[nodiscard]] EChinaMarketDataSourceServer GetRTServer() const { return m_iChinaMarketRealtimeServer; }
	[[nodiscard]] bool IsUsingSinaRTServer() const noexcept { return m_iChinaMarketRealtimeServer == SinaRealTime_; }
	[[nodiscard]] bool IsUsingTengxunRTServer() const noexcept { return m_iChinaMarketRealtimeServer == TengxunRealTime_; }
	[[nodiscard]] bool IsUsingTengxunDayLineServer() const noexcept { return m_bUsingTengxunDayLineServer; }
	void SetUsingTengxunDayLineServer(const bool bUsingTengxunDayLineServer) noexcept {
		m_bUsingTengxunDayLineServer = bUsingTengxunDayLineServer;
		m_fUpdateDB = true;
	}
	[[nodiscard]] bool IsUsingEastmoneyDayLineServer() const noexcept { return m_bUsingEastMoneyDayLineServer; }
	void SetUsingEastMoneyDayLineServer(const bool bUsingEastMoneyDayLineServer) noexcept {
		m_bUsingEastMoneyDayLineServer = bUsingEastMoneyDayLineServer;
		m_fUpdateDB = true;
	}

	void SetCurrentStock(const string& stock) noexcept { m_strCurrentStock = stock; }
	string GetCurrentStock() const noexcept { return m_strCurrentStock; }

	// Tiingo.com
	void ChangeTiingoAccountTypeToFree();
	void ChangeTiingoAccountTypeToPaid();
	bool IsPaidTypeTiingoAccount() const noexcept { return m_bTiingoAccountFeePaid; }
	[[nodiscard]] string GetTiingoToken() noexcept { return m_strTiingoToken; }
	void SetTiingoToken(const string& s) noexcept { m_strTiingoToken = s; }

	[[nodiscard]] local_days GetTiingoFundamentalsMetaUpdateDate() const noexcept { return m_lTiingoFundamentalsMetaUpdateDate; }
	void SetTiingoFundamentalsMetaUpdateDate(const local_days lTiingoFundamentalsMetaUpdateDate) noexcept {
		m_lTiingoFundamentalsMetaUpdateDate = lTiingoFundamentalsMetaUpdateDate;
		m_fUpdateDB = true;
	}

	[[nodiscard]] local_days GetTiingoCryptoSymbolUpdateDate() const noexcept { return m_lTiingoCryptoSymbolUpdateDate; }
	void SetTiingoCryptoSymbolUpdateDate(const local_days lTiingoCryptoSymbolUpdateDate) noexcept {
		m_lTiingoCryptoSymbolUpdateDate = lTiingoCryptoSymbolUpdateDate;
		m_fUpdateDB = true;
	}

	[[nodiscard]] local_days GetTiingoIEXTopOfBookUpdateDate() const noexcept { return m_lTiingoIEXTopOfBookUpdateDate; }
	void SetTiingoIEXTopOfBookUpdateDate(const local_days lTiingoIEXTopOfBookUpdateDate) noexcept {
		m_lTiingoIEXTopOfBookUpdateDate = lTiingoIEXTopOfBookUpdateDate;
		m_fUpdateDB = true;
	}

	[[nodiscard]] local_days GetTiingoStockDayLineProcessedDate() const noexcept { return m_lTiingoStockDayLineProcessedDate; }
	void SetTiingoStockDayLineProcessedDate(const local_days lTiingoStockDayLineProcessedDate) noexcept {
		m_lTiingoStockDayLineProcessedDate = lTiingoStockDayLineProcessedDate;
		m_fUpdateDB = true;
	}

	[[nodiscard]] local_days GetTiingoStock52WeekHighLowUpdateDate() const noexcept { return m_lTiingoStock52WeekHighLowUpdateDate; }
	void SetTiingoStock52WeekHighLowUpdateDate(const local_days l52WeekHighLowUpdateDate) noexcept {
		m_lTiingoStock52WeekHighLowUpdateDate = l52WeekHighLowUpdateDate;
		m_fUpdateDB = true;
	}

	[[nodiscard]] int GetTiingoHourLyRequestLimit() const noexcept { return m_iTiingoHourLyRequestLimit; }
	void SetTiingoHourLyRequestLimit(const int iTiingoHourLyRequestLimit) noexcept {
		m_fUpdateDB = true;
		m_iTiingoHourLyRequestLimit = iTiingoHourLyRequestLimit;
	}
	[[nodiscard]] long GetTiingoDailyRequestLimit() const noexcept { return m_lTiingoDailyRequestLimit; }
	void SetTiingoDailyRequestLimit(const long lTiingoDailyRequestLimit) noexcept {
		m_fUpdateDB = true;
		m_lTiingoDailyRequestLimit = lTiingoDailyRequestLimit;
	}

	// Alpha Vantage
	[[nodiscard]] string GetAlphaVantageToken() const noexcept { return m_strAlphaVantageToken; }

	// Alpaca 
	string GetAlpacaApiKey() const noexcept { return m_strAlpacaApiKey; }
	void SetAlpacaApiKey(const string& key) noexcept { m_strAlpacaApiKey = key; }
	string GetAlpacaSecretKey() const noexcept { return m_strAlpacaSecretKey; }
	void SetAlpacaSecretKey9(const string& secretKey) { m_strAlpacaSecretKey = secretKey; }
	int GetMaxDaysPerRequest() const noexcept { return m_iMaxDaysPerRequest; }
	void SetMaxDaysPerRequest(int iDays) noexcept { m_iMaxDaysPerRequest = iDays; }

	// WebSocket
	[[nodiscard]] bool IsUsingFinnhubWebSocket() const noexcept { return m_bUsingFinnhubWebSocket; }
	void SetUsingFinnhubWebSocket(const bool bUsingFinnhubWebSocket) noexcept { m_bUsingFinnhubWebSocket = bUsingFinnhubWebSocket; }

	[[nodiscard]] bool IsUsingTiingoIEXWebSocket() const noexcept { return m_bUsingTiingoIEXWebSocket; }
	void SetUsingTiingoIEXWebSocket(const bool bUsingTiingoIEXWebSocket) noexcept {
		m_fUpdateDB = true;
		m_bUsingTiingoIEXWebSocket = bUsingTiingoIEXWebSocket;
	}

	[[nodiscard]] bool IsUsingTiingoCryptoWebSocket() const noexcept { return m_bUsingTiingoCryptoWebSocket; }
	void SetUsingTiingoCryptoWebSocket(const bool bUsingTiingoCryptoWebSocket) noexcept {
		m_fUpdateDB = true;
		m_bUsingTiingoCryptoWebSocket = bUsingTiingoCryptoWebSocket;
	}

	[[nodiscard]] bool IsUsingTiingoForexWebSocket() const noexcept { return m_bUsingTiingoForexWebSocket; }
	void SetUsingTiingoForexWebSocket(const bool bUsingTiingoForexWebSocket) noexcept {
		m_fUpdateDB = true;
		m_bUsingTiingoForexWebSocket = bUsingTiingoForexWebSocket;
	}

	[[nodiscard]] bool IsUsingAlpacaIEXWebSocket() const noexcept { return m_bUsingAlpacaIEXWebSocket; }
	void SetUsingAlpacaIEXWebSocket(const bool bUsingAlpacaIEXWebSocket) noexcept {
		m_fUpdateDB = true;
		m_bUsingAlpacaIEXWebSocket = bUsingAlpacaIEXWebSocket;
	}

	// ChinaMarket
	[[nodiscard]] int GetSavingChinaMarketStockDayLineThread() const noexcept { return m_iSavingChinaMarketStockDayLineThread; }
	void SetSavingChinaMarketStockDayLineThread(const int iSavingChinaMarketStockDayLineThread) noexcept {
		m_fUpdateDB = true;
		m_iSavingChinaMarketStockDayLineThread = iSavingChinaMarketStockDayLineThread;
	}

	[[nodiscard]] bool IsFastInquiringRTData() const noexcept { return m_bFastInquiringRTData; }
	void SetFastInquiringRTData(const bool fFlag) noexcept {
		m_fUpdateDB = true;
		m_bFastInquiringRTData = fFlag;
	}

	[[nodiscard]] int GetNumberOfRTDataSource() const noexcept { return m_iNumberOfRTDataSource; }
	void SetNumberOfRTDataSource(const int iNumber) noexcept { m_iNumberOfRTDataSource = iNumber; }
	[[nodiscard]] int GetSinaRTDataInquiryPerTime() const noexcept { return m_iSinaRTDataInquiryPerTime; }
	void SetSinaRTDataInquiryPerTime(const int iNumber) noexcept { m_iSinaRTDataInquiryPerTime = iNumber; }
	[[nodiscard]] int GetTengxunRTDataInquiryPerTime() const noexcept { return m_iTengxunRTDataInquiryPerTime; }
	void SetTengxunRTDataInquiryPerTime(const int iNumber) noexcept { m_iTengxunRTDataInquiryPerTime = iNumber; }

	// data update rate
	[[nodiscard]] int GetStockProfileUpdateRate() const noexcept { return m_iStockProfileUpdateRate; }
	void SetStockProfileUpdateRate(const int iRate) noexcept {
		m_fUpdateDB = true;
		m_iStockProfileUpdateRate = iRate;
	}

	[[nodiscard]] int GetStockBasicFinancialUpdateRate() const noexcept { return m_iStockBasicFinancialUpdateRate; }
	void SetStockBasicFinancialUpdateRate(const int iRate) noexcept {
		m_fUpdateDB = true;
		m_iStockBasicFinancialUpdateRate = iRate;
	}

	[[nodiscard]] int GetInsideTransactionUpdateRate() const noexcept { return m_iInsideTransactionUpdateRate; }
	void SetInsideTransactionUpdateRate(const int iRate) noexcept {
		m_fUpdateDB = true;
		m_iInsideTransactionUpdateRate = iRate;
	}

	[[nodiscard]] int GetInsideSentimentUpdateRate() const noexcept { return m_iInsideSentimentUpdateRate; }
	void SetInsideSentimentUpdateRate(const int iRate) noexcept {
		m_fUpdateDB = true;
		m_iInsideSentimentUpdateRate = iRate;
	}

	[[nodiscard]] int GetStockPeerUpdateRate() const noexcept { return m_iStockPeerUpdateRate; }
	void SetStockPeerUpdateRate(const int iRate) noexcept {
		m_fUpdateDB = true;
		m_iStockPeerUpdateRate = iRate;
	}

	[[nodiscard]] int GetEPSSurpriseUpdateRate() const noexcept { return m_iEPSSurpriseUpdateRate; }
	void SetEPSSurpriseUpdateRate(const int iRate) noexcept {
		m_fUpdateDB = true;
		m_iEPSSurpriseUpdateRate = iRate;
	}

	[[nodiscard]] int GetSECFilingsUpdateRate() const noexcept { return m_iSECFilingsUpdateRate; }
	void SetSECFilingsUpdateRate(const int iRate) noexcept {
		m_fUpdateDB = true;
		m_iSECFilingsUpdateRate = iRate;
	}

	[[nodiscard]] int GetTiingoStockDailyMetaUpdateRate() const noexcept { return m_iTiingoStockDailyMetaUpdateRate; }
	void SetTiingoStockDailyMetaUpdateRate(const int iRate) noexcept {
		m_fUpdateDB = true;
		m_iTiingoStockDailyMetaUpdateRate = iRate;
	}
	[[nodiscard]] int GetTiingoCompanyFinancialStateUpdateRate() const noexcept { return m_iTiingoCompanyFinancialStateUpdateRate; }
	void SetTiingoCompanyFinancialStateUpdateRate(const int iRate) noexcept {
		m_fUpdateDB = true;
		m_iTiingoCompanyFinancialStateUpdateRate = iRate;
	}

	[[nodiscard]] string GetBenchmarkTestFileDirectory() const noexcept { return m_strBenchmarkTestFileDirectory; }
	void SetBenchmarkTestFileDirectory(const string& strFileDirectory) {
		m_fUpdateDB = true;
		m_strBenchmarkTestFileDirectory = strFileDirectory;
	}

	void SetSystemDisplayRect(const RECT rect) noexcept { m_rSystemDisplay = rect; }
	void SetSystemDisplayRect(const int cx, const int cy) noexcept {
		m_rSystemDisplay.left = 0;
		m_rSystemDisplay.right = cx;
		m_rSystemDisplay.top = 0;
		m_rSystemDisplay.bottom = cy;
	}

	[[nodiscard]] RECT GetSystemDisplayRect() const noexcept { return m_rSystemDisplay; }
	[[nodiscard]] int GetSystemDisplayHeight() const noexcept { return m_rSystemDisplay.bottom - m_rSystemDisplay.top; }
	[[nodiscard]] int GetSystemDisplayWidth() const noexcept { return m_rSystemDisplay.right - m_rSystemDisplay.left; }
	void SetCurrentWindowRect(const RECT rect) noexcept { m_rCurrentWindow = rect; }

	void SetCurrentWindowRect(const int cx, const int cy) noexcept {
		m_rCurrentWindow.left = 0;
		m_rCurrentWindow.right = cx;
		m_rCurrentWindow.top = 0;
		m_rCurrentWindow.bottom = cy;
	}

	[[nodiscard]] RECT GetCurrentWindowRect() const noexcept { return m_rCurrentWindow; }
	[[nodiscard]] int GetCurrentWindowHeight() const noexcept { return m_rCurrentWindow.bottom - m_rCurrentWindow.top; }
	[[nodiscard]] int GetCurrentWindowWidth() const noexcept { return m_rCurrentWindow.right - m_rCurrentWindow.left; }

	// 测试系统选项

	[[nodiscard]] bool IsInitialized() const noexcept { return m_fInitialized; }

	bool IsUpdateDB() const noexcept { return m_fUpdateDB; }
	void SetUpdateDB(bool fFlag) noexcept { m_fUpdateDB = fFlag; }

	// 无需存储
	void SetThreadPoolExecutorCurrencyLevel(int level) noexcept { m_iThreadPoolExecutorConcurrencyLevel = level; }
	int GetThreadPoolExecutorCurrencyLevel() const noexcept { return m_iThreadExecutorConcurrencyLevel; }
	void SetThreadExecutorCurrencyLevel(int level) noexcept { m_iThreadExecutorConcurrencyLevel = level; }
	int GetThreadExecutorCurrencyLevel() const noexcept { return m_iThreadExecutorConcurrencyLevel; }
	void SetBackgroundExecutorCurrencyLevel(int level) noexcept { m_iBackgroundExecutorConcurrencyLevel = level; }
	int GetBackgroundExecutorCurrencyLevel() const noexcept { return m_iBackgroundExecutorConcurrencyLevel; }

	void SetExitingSystem(const bool bExit) { m_fExitingSystem = bExit; }
	bool IsExitingSystem() { return m_fExitingSystem; }
	void SetExitingCalculatingRS(const bool bExit) { m_fExitingCalculatingRS = bExit; }
	bool IsExitingCalculatingRS() const { return m_fExitingCalculatingRS; }
	void SetWorkingMode(const bool bNormal) { m_fWorkingMode = bNormal; }
	bool IsWorkingMode() const { return m_fWorkingMode; }
	void SetTiingoAccountAddOnPaid(const bool bNormal) { m_fTiingoAccountAddOnPaid = bNormal; }
	bool IsTiingoAccountAddOnPaid() const { return m_fTiingoAccountAddOnPaid; }

	// 各日线放大比率
	static int GetChinaStockDayLineRatio() noexcept;
	static int GetFinnhubStockDayLineRatio() noexcept;
	static int GetFinnhubCryptoDayLineRatio() noexcept;
	static int GetFinnhubForexDayLineRatio() noexcept;
	static int GetTiingoStockDayLineRatio() noexcept;

	bool IsInitialized() { return sm_bInitialized; }

protected:
	static bool sm_bInitialized; // 使用静态变量来保证只生成唯一实列。
	string m_strDirectory; // 配置文件目录
	string m_strFileName{ "SystemConfiguration.json" }; // 配置文件名称

	// 环境配置
	int m_iDisplayPropertyPage{ 0 }; // application : 0, 

	// 系统配置
	int m_iLogLevel{ SPDLOG_LEVEL_TRACE }; // spdlog日志文件记录等级: trace, debug, info, warn, error, critical, off。默认记录等级为跟踪级（所有日志皆记录）
	bool m_bDebugMode{ false }; // 系统是否是测试状态
	bool m_bReloadSystem{ true }; // 系统是否允许周期性重启
	string m_strDatabaseAccountName{ "FireBird" }; // 数据库账户名称
	string m_strDatabaseAccountPassword{ "firebird" }; // 数据库账户密码
	int m_iBackgroundThreadPermittedNumber{ 8 }; // 后台线程最大允许值

	// 系统参数
	EChinaMarketDataSourceServer m_iChinaMarketRealtimeServer{ SinaRealTime_ }; // 中国市场实时数据服务器.0:新浪实时数据服务器； 1:网易实时数据服务器。
	bool m_bUsingEastMoneyDayLineServer{ true };
	bool m_bUsingTengxunDayLineServer{ true };
	milliseconds m_chinaMarketRTDataInquiryTime{ 250 }; // 中国市场实时数据查询间隔时间,单位为毫秒
	bool m_bInquireChinaStockDayLineFirstUsingTengxunServer{ false }; //优先使用Tengxun服务器从头开始查，eastMoney倒着查。

	// World Market
	local_seconds m_lsMarketResettingTime{ 17h }; // 默认市场重置时间为170000
	string m_strFinnhubToken{ "" }; // 令牌
	bool m_bFinnhubAccountFeePaid{ true }; // 付费账户或者免费账户
	milliseconds m_worldMarketFinnhubInquiryTime{ 60000 / 30 }; // 默认每分钟最多查询50次。付费账户每分钟300次（实时数据为900次），免费账户每分钟60次。
	milliseconds m_worldMarketTiingoInquiryTime{ 3600000 / 500 };// 每次查询间隔时间，单位为毫秒。付费账户每小时20000次，免费账户每小时500次。
	milliseconds m_worldMarketAlphaVantageInquiryTime{ 3600000 / 1000 }; // 每次查询间隔时间，单位为毫秒.默认每小时最多查询1000次
	milliseconds m_worldMarketAlpacaInquiryTime{ 60000 / 40 }; // 每次查询间隔时间，单位为毫秒.免费账户每分钟最多查询200次，这里设为50次/分钟。
	string m_strCurrentStock{ "" }; // 当前所选股票

	// Tiingo.com
	bool m_bTiingoAccountFeePaid{ true };
	string m_strTiingoToken{ "" };
	local_days m_lTiingoFundamentalsMetaUpdateDate{ 1980y / 01 / 01 };
	local_days m_lTiingoCryptoSymbolUpdateDate{ 1980y / 01 / 01 };
	local_days m_lTiingoIEXTopOfBookUpdateDate{ 1980y / 01 / 01 };
	local_days m_lTiingoStockDayLineProcessedDate{ 1980y / 01 / 01 };
	local_days m_lTiingoStock52WeekHighLowUpdateDate{ 1980y / 01 / 01 };
	int m_iTiingoHourLyRequestLimit{ 500 };
	long m_lTiingoDailyRequestLimit{ 20000 };
	long long m_llTiingoBandWidth{ 5368709120 };
	long long m_llTiingoBandWidthLeft{ 5368709120 };

	// AlphaVantage.co
	string m_strAlphaVantageToken{ "ZXN06FNPO7C23LRS" }; // 
	string m_strAlphaVantageToken2{ "RPKDBN0TEW83ML5A" }; // 0可能是O

	// Alpaca
	string m_strAlpacaApiKey{ "PK3J5QOOORALNDMELW2XS5RDZX" };
	string m_strAlpacaSecretKey{ "DybHyD53p5KCGLaSPd6oa6dKwA1cvtgSM5UGvC73oAfk" };
	int m_iMaxDaysPerRequest{ 10000 }; // 日线数据单次申请最大数量

	// WebSocket
	bool m_bUsingFinnhubWebSocket{ true };
	bool m_bUsingTiingoIEXWebSocket{ true };
	bool m_bUsingTiingoCryptoWebSocket{ true };
	bool m_bUsingTiingoForexWebSocket{ true };
	bool m_bUsingAlpacaIEXWebSocket{ true };

	// ChinaMarket
	int m_iSavingChinaMarketStockDayLineThread{ 4 }; // 存储日线历史数据时的并发线程数。
	bool m_bFastInquiringRTData{ false };
	int m_iNumberOfRTDataSource{ 4 }; // 实时数据申请引擎数， 默认为4
	int m_iSinaRTDataInquiryPerTime{ 850 }; // 新浪实时数据每次查询股票数
	int m_iTengxunRTDataInquiryPerTime{ 900 }; // 腾讯实时数据每次查询股票数

	// 网络数据更新频率（以天数记）
	// Finnhub数据
	int m_iStockProfileUpdateRate{ 365 };  // 股票概况更新频率，单位为天。默认为365天。
	int m_iInsideTransactionUpdateRate{ 30 };  // 内部交易更新频率，单位为天。默认为30天
	int m_iInsideSentimentUpdateRate{ 30 }; // 内部交易情绪更新频率，单位为天。默认为30天。
	int m_iStockBasicFinancialUpdateRate{ 45 }; // 基本财务更新频率，单位为天。默认为45天。
	int m_iStockPeerUpdateRate{ 90 }; // 股票对手更新频率，单位为天。默认为90天
	int m_iEPSSurpriseUpdateRate{ 90 }; // 默认90天更新一次
	int m_iSECFilingsUpdateRate{ 30 }; // 默认30天更新一次
	// Tiingo 数据
	int m_iTiingoStockDailyMetaUpdateRate{ 30 };
	int m_iTiingoCompanyFinancialStateUpdateRate{ 30 }; // Tiingo公司金融数据更新

	// 测试系统
	string m_strBenchmarkTestFileDirectory{ "C:\\FireBird\\Test Data\\Benchmark\\" }; // 性能测试文件所在的目录

	bool m_fUpdateDB{ false };
	bool m_fInitialized{ false };

	// 以下为无需存储之系统参数
	//
	// 具体工作计算机的参数
	RECT m_rSystemDisplay{ CRect(0, 0, 2600, 1600) }; // 显示器位素面积
	RECT m_rCurrentWindow{ CRect(0, 0, 2600, 1600) }; // 当前窗口位素面积

	//无需存储的变量
	int m_iThreadPoolExecutorConcurrencyLevel{ 1 }; // 一般是CPU的逻辑核心数
	int m_iThreadExecutorConcurrencyLevel{ 1 }; // 数量很大。
	int m_iBackgroundExecutorConcurrencyLevel{ 1 }; // 一般是CUP逻辑核的4倍。

	std::atomic_bool m_fExitingSystem{ false }; //  系统退出标识，用于终止其他线程。
	bool m_fExitingCalculatingRS{ false }; // 用于通知工作线程退出的信号
	bool m_fWorkingMode{ true }; // 正常模式标识，默认为真。系统需要在启动时设置此标识，否则只有读取数据库的权利，无法添加和更改。
	bool m_fTiingoAccountAddOnPaid{ true }; // Tiingo账户AddOn功能已购买。默认为真，申请第一个financial state时判断此标识的真伪。
};

extern std::string gl_sSystemConfiguration; // 系统配置信息

inline CSystemConfiguration gl_systemConfiguration;
