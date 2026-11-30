#include "pch.h"

#include "systemData.h"
#include "SystemMessage.h"

#include "WorldMarket.h"

#include "thread.h"

#include "InaccessibleSymbol.h"

#include "FinnhubDataSource.h"

#include "FinnhubWebSocket.h"
#include "TiingoIEXWebSocket.h"
#include "TiingoForexWebSocket.h"
#include "TiingoCryptoWebSocket.h"

#include "ChinaMarket.h"
#include "TiingoDataSource.h"
#include "TimeConvert.h"
#include "FinnhubForex.h"

#include "MarketStatus.h"
#include "MarketHoliday.h"
#include "FinnhubCrypto.h"
#include "FinnhubStock.h"
#include "TiingoCandleLine.h"
#include "TiingoStock.h"

#include <sqlpp23/sqlpp23.h>

#include "AlpacaDataSource.h"
#include "AlpacaIEXWebSocket.h"
#include "containerAlpacaStockSymbol.h"
#include "ContainerFinnhubStock.h"
#include "containerChosenCrypto.h"
#include "ContainerChosenForex.h"
#include "ContainerFinnhubCountry.h"
#include "ContainerFinnhubCrypto.h"
#include "ContainerFinnhubCryptoExchange.h"
#include "ContainerFinnhubEconomicCalendar.h"
#include "ContainerFinnhubForexExchange.h"
#include "containerFinnhubForexSymbol.h"
#include "ContainerStockExchange.h"
#include "ContainerTiingoChosenStock.h"
#include "ContainerTiingoCryptoSymbol.h"
#include "ContainerTiingoFundamentalDefinition.h"
#include "ContainerTiingoStock.h"
#include "ContainerTiingoSymbol.h"
#include "dataBaseConnector.h"
#include "log.h"
#include "MarketTask.h"
#include "StockMarketSQLTable.h"
#include "SystemConfiguration.h"

using namespace std;

namespace {
	template <typename TWebSocket>
	void ProcessWebSocketDataGeneric(const TWebSocket& pWebSocket, const std::string& prefix, const std::function<void(size_t)>& setProcessedFunc) {
		const auto total = pWebSocket->DataSize();
		size_t iTotalDataSize = 0;
		for (size_t i = 0; i < total; i++) {
			const auto pString = pWebSocket->PopData();
			if (!pString) break;
			if (!pString->empty()) {
				std::string strMessage = prefix;
				strMessage += *pString;
				gl_systemMessage.PushWebSocketInfoMessage(strMessage);
				iTotalDataSize += pString->size();
				pWebSocket->ParseWebSocketData(pString);
			}
		}
		setProcessedFunc(iTotalDataSize);
	}
}

CWorldMarket::CWorldMarket() {
	ABSL_DCHECK(gl_systemConfiguration.IsInitialized());
	if (static int siInstance = 0; ++siInstance > 1) {
		ABSL_DLOG(INFO) << "CWorldMarket市场变量只允许存在一个实例\n";
	}

	gl_pDataContainerStockExchange->LoadDB(); // 交易所信息只需装载一次。

	m_strMarketId = "US";
	m_exchange = gl_pDataContainerStockExchange->GetItem(m_strMarketId);
	ABSL_DCHECK(m_exchange != nullptr);
	m_strLocalMarketTimeZone = "America/New_York";
	CreateLocalTimeZone(m_strLocalMarketTimeZone);// 美国股市使用美东标准时间, 美国股市开市时间为九点三十分

	// 无需（也无法）每日更新的变量放在这里
	m_lCurrentUpdateEPSSurprisePos = 0;
	m_lCurrentUpdateDayLinePos = 0; // 由于证券代码总数有二十万之多，无法在一天之内更新完，故不再重置此索引。
	m_bFinnhubWebSiteAccessible = true;

	CalculateTime();

	m_pvMarketStatus = make_shared<vector<CMarketStatus>>();
	m_pvMarketHoliday = make_shared<vector<CMarketHoliday>>();

	Reset();

	AddTask(WORLD_MARKET_CREATE_TASK_, local_seconds(1s));
}

CWorldMarket::~CWorldMarket() {
	CloseAllThread();
}

void CWorldMarket::Reset() {
	m_iDayLineSaved = 0;

	ResetFinnhub();
	ResetTiingo();
	ResetDataContainer();
}

void CWorldMarket::ResetFinnhub() {
	SetSystemReady(false); // 市场初始状态为未设置好。
	if (IsEarlyThen(gl_finnhubInaccessibleExchange.GetUpdateDate(), GetMarketDate(), 7)) {
		gl_finnhubInaccessibleExchange.Clear(); // 不使用更新时间早于一周的数据。清除之，让系统自动查验新的状态。
		gl_finnhubInaccessibleExchange.SetUpdateDate(GetMarketDate());
	}
	m_pvMarketStatus->clear();
	m_pvMarketHoliday->clear();
}

void CWorldMarket::ResetTiingo() {
	if (IsEarlyThen(gl_tiingoInaccessibleStock.GetUpdateDate(), GetMarketDate(), 7)) {
		gl_tiingoInaccessibleStock.Clear(); // 不使用更新时间早于一周的数据。清除之，让系统自动查验新的状态。
		gl_tiingoInaccessibleStock.SetUpdateDate(GetMarketDate());
	}
}

void CWorldMarket::ResetDataContainer() {
	gl_pDataContainerFinnhubForexExchange->Reset();
	gl_pDataContainerFinnhubCryptoExchange->Reset();
	gl_pDataFinnhubForexSymbol->Reset();
	gl_pDataFinnhubCryptoSymbol->Reset();
	gl_pDataContainerFinnhubCountry->Reset();
	gl_pDataContainerFinnhubEconomicCalendar->Reset();

	gl_pDataContainerFinnhubStock->Reset();

	gl_pDataContainerTiingoStock->Reset();
	gl_pDataContainerTiingoNewSymbol->Reset();
	gl_pDataContainerTiingoDelistedSymbol->Reset();
	gl_pDataContainerTiingoCryptoSymbol->Reset();

	gl_pDataContainerTiingoChosenStock->Reset();
	gl_pDataContainerChosenWorldForex->Reset();
	gl_pDataContainerChosenWorldCrypto->Reset();

	gl_pDataContainerAlpacaStockSymbol->Reset();
}

void CWorldMarket::ResetMarket() {
	m_fResettingMarket = true;

	Reset();

	gl_pDataContainerAlpacaStockSymbol->LoadProfileDB();

	gl_pDataContainerFinnhubCountry->LoadDB();
	gl_pDataContainerFinnhubStock->LoadProfileDB();
	gl_pDataContainerFinnhubForexExchange->LoadDB();
	gl_pDataFinnhubForexSymbol->LoadProfileDB();
	gl_pDataContainerFinnhubCryptoExchange->LoadDB();
	gl_pDataFinnhubCryptoSymbol->LoadProfileDB();
	gl_pDataContainerFinnhubEconomicCalendar->LoadDB();

	gl_pDataContainerTiingoStock->LoadProfileDB();
	gl_pDataContainerTiingoCryptoSymbol->LoadDB();
	gl_pDataContainerTiingoFundamentalDefinition->LoadDB();

	// 各chosenContainer要在装载Finnhub和Tiingo股票之后再加载
	ABSL_DCHECK(gl_pDataContainerTiingoStock->IsDataLoaded());
	ABSL_DCHECK(gl_pDataContainerFinnhubStock->IsDataLoaded());
	gl_pDataContainerTiingoChosenStock->LoadDB();
	gl_pDataContainerChosenWorldCrypto->LoadDB();
	gl_pDataContainerChosenWorldForex->LoadDB();

	for (const auto& pDataSource : m_vDataSource) {
		pDataSource->Reset();
	}

	string s = "重置World Market于美东标准时间：" + std::format("{:%T}", m_marketClock);
	gl_systemMessage.PushInformationMessage(s);

	m_fResettingMarket = false;
}

bool CWorldMarket::IsResetTime() {
	return GetMarketTime() > GetPrevTime(GetResetTime(), 0h, 10min, 0s) && GetMarketTime() < GetNextTime(GetResetTime(), 0h, 5min, 0s);
}

chrono::local_seconds CWorldMarket::GetResetTime() {
	return gl_systemConfiguration.GetWorldMarketResettingTime();
}

void CWorldMarket::PrepareToCloseMarket() {
	//ABSL_DCHECK(gl_systemConfiguration.IsExitingSystem());
	DisconnectAllWebSocket();
}

void CWorldMarket::CloseAllThread() {
	if (m_jtUpdateFinnhubIndustryDB.joinable()) {
		m_jtUpdateFinnhubIndustryDB.request_stop();
		m_jtUpdateFinnhubIndustryDB.join();
	}
	if (m_jtUpdateFinnhubCompanyNewsDB.joinable()) {
		m_jtUpdateFinnhubCompanyNewsDB.request_stop();
		m_jtUpdateFinnhubCompanyNewsDB.join();
	}
	if (m_jtUpdateFinnhubCryptoExchangeDB.joinable()) {
		m_jtUpdateFinnhubCryptoExchangeDB.request_stop();
		m_jtUpdateFinnhubCryptoExchangeDB.join();
	}
	if (m_jtUpdateFinnhubEPSSurpriseDB.joinable()) {
		m_jtUpdateFinnhubEPSSurpriseDB.request_stop();
		m_jtUpdateFinnhubEPSSurpriseDB.join();
	}
	if (m_jtUpdateFinnhubCryptoSymbolDB.joinable()) {
		m_jtUpdateFinnhubCryptoSymbolDB.request_stop();
		m_jtUpdateFinnhubCryptoSymbolDB.join();
	}
	if (m_jtUpdateFinnhubEconomicCalendarDB.joinable()) {
		m_jtUpdateFinnhubEconomicCalendarDB.request_stop();
		m_jtUpdateFinnhubEconomicCalendarDB.join();
	}
	if (m_jtUpdateFinnhubForexExchangeDB.joinable()) {
		m_jtUpdateFinnhubForexExchangeDB.request_stop();
		m_jtUpdateFinnhubForexExchangeDB.join();
	}
	if (m_jtUpdateFinnhubForexSymbolDB.joinable()) {
		m_jtUpdateFinnhubForexSymbolDB.request_stop();
		m_jtUpdateFinnhubForexSymbolDB.join();
	}
	if (m_jtUpdateFinnhubStockProfileDB.joinable()) {
		m_jtUpdateFinnhubStockProfileDB.request_stop();
		m_jtUpdateFinnhubStockProfileDB.join();
	}
	if (m_jtUpdateFinnhubInsiderTransactionDB.joinable()) {
		m_jtUpdateFinnhubInsiderTransactionDB.request_stop();
		m_jtUpdateFinnhubInsiderTransactionDB.join();
	}
	if (m_jtUpdateFinnhubInsiderSentimentDB.joinable()) {
		m_jtUpdateFinnhubInsiderSentimentDB.request_stop();
		m_jtUpdateFinnhubInsiderSentimentDB.join();
	}
	if (m_jtUpdateSECFilingsDB.joinable()) {
		m_jtUpdateSECFilingsDB.request_stop();
		m_jtUpdateSECFilingsDB.join();
	}

	if (m_jtProcessTiingoDayLine.joinable()) {
		m_jtProcessTiingoDayLine.request_stop();
		m_jtProcessTiingoDayLine.join();
	}
	if (m_jtRebuildStockSplitDB.joinable()) {
		m_jtRebuildStockSplitDB.request_stop();
		m_jtRebuildStockSplitDB.join();
	}
	if (m_jtUpdateTiingoCryptoSymbolDB.joinable()) {
		m_jtUpdateTiingoCryptoSymbolDB.request_stop();
		m_jtUpdateTiingoCryptoSymbolDB.join();
	}
	if (m_jtUpdateTiingoFundamentalDefinitionDB.joinable()) {
		m_jtUpdateTiingoFundamentalDefinitionDB.request_stop();
		m_jtUpdateTiingoFundamentalDefinitionDB.join();
	}
	if (m_jtUpdateTiingoFinancialStateDB.joinable()) {
		m_jtUpdateTiingoFinancialStateDB.request_stop();
		m_jtUpdateTiingoFinancialStateDB.join();
	}

	if (m_jtUpdateTiingoStockDayLineDB.joinable()) {
		m_jtUpdateTiingoStockDayLineDB.request_stop();
		m_jtUpdateTiingoStockDayLineDB.join();
	}
	if (m_jtUpdateTiingoStockProfileDB.joinable()) {
		m_jtUpdateTiingoStockProfileDB.request_stop();
		m_jtUpdateTiingoStockProfileDB.join();
	}
	if (m_jtCreateTiingoTradeDayDayLineDB.joinable()) {
		m_jtCreateTiingoTradeDayDayLineDB.request_stop();
		m_jtCreateTiingoTradeDayDayLineDB.join();
	}
	if (m_jtUpdateTiingoChosenStockDB.joinable()) {
		m_jtUpdateTiingoChosenStockDB.request_stop();
		m_jtUpdateTiingoChosenStockDB.join();
	}
	if (m_jtDeleteDelistedTiingoStock.joinable()) {
		m_jtDeleteDelistedTiingoStock.request_stop();
		m_jtDeleteDelistedTiingoStock.join();
	}
	if (m_jtRebuildTiingoIndustryRS.joinable()) {
		m_jtRebuildTiingoIndustryRS.request_stop();
		m_jtRebuildTiingoIndustryRS.join();
	}

	if (m_jtCalculateNasdaq100.joinable()) {
		m_jtCalculateNasdaq100.request_stop();
		m_jtCalculateNasdaq100.join();
	}
}

//////////////////////////////////////////////////////////////////////////////////////
//
// 各任务调度函数
//
// todo 采用concurrencpp::timer后，可以将此函数的各项任务分配为定时器所驱动的工作线程任务。
//
//////////////////////////////////////////////////////////////////////////////////////
int CWorldMarket::ProcessTask() {
	if (IsMarketTaskEmpty()) return false;
	const auto pTask = GetMarketTask();
	if (GetMarketTime() >= pTask->GetTime()) {
		DiscardCurrentMarketTask();
		switch (pTask->GetType()) {
		case WORLD_MARKET_CREATE_TASK_: // 生成其他任务
			TaskCreateTask();
			break;
		case WORLD_MARKET_CHECK_SYSTEM_READY_: // 170000重启系统
			TaskCheckMarketReady();
			break;
		case WORLD_MARKET_RESET_: // 170000重启系统
			TaskResetMarket();
			break;
		case WORLD_MARKET_UPDATE_DB_:
			if (!IsTimeToResetSystem(GetMarketTime())) {// 下午五时重启系统，各数据库需要重新装入，故而此时不允许更新数据库。
				TaskUpdateWorldMarketDB();
			}
			break;
		case WORLD_MARKET_MONITOR_ALL_WEB_SOCKET_:
			TaskMonitorWebSocket();
			break;
		case WORLD_MARKET_PROCESS_WEB_SOCKET_DATA_:
			TaskProcessWebSocketData();
			TaskPerSecond();
			break;
		case WORLD_MARKET_CALCULATE_NASDAQ100_200MA_UPDOWN_RATE_:
			TaskCalculateNasdaq100MA200UpDownRate();
			break;
		case WORLD_MARKET_CONNECT_FINNHUB_WEB_SOCKET_:
			ABSL_DCHECK(!gl_systemConfiguration.IsUsingFinnhubWebSocket());
			gl_systemConfiguration.SetUsingFinnhubWebSocket(true); // 只设置标识，实际启动由其他任务完成。
			break;
		case WORLD_MARKET_TIINGO_INQUIRE_IEX_TOP_OF_BOOK_:
			if (gl_pWorldMarket->GetMarketDate() == gl_pWorldMarket->GetCurrentTradeDate()
				&& GetMarketTime() < gl_pWorldMarket->GetMarketCloseTime() + 2h) {
				AddTask(WORLD_MARKET_TIINGO_INQUIRE_IEX_TOP_OF_BOOK_, gl_pWorldMarket->GetMarketCloseTime() + 2h);
			}
			else { // 当日18时之后或者第二日交易时间前
				gl_pTiingoDataSource->SetUpdateIEXTopOfBook(true); //
			}
			break;
		case WORLD_MARKET_TIINGO_INQUIRE_DAYlINE_:
			if (gl_pWorldMarket->GetMarketDate() == gl_pWorldMarket->GetCurrentTradeDate() && GetMarketTime() < local_seconds(20h)) {
				AddTask(WORLD_MARKET_TIINGO_INQUIRE_DAYlINE_, local_seconds(20h));
			}
			else { // 当日20时之后或者第二日交易时间前
				gl_pTiingoDataSource->SetUpdateStockDailyMeta(true);
				gl_pTiingoDataSource->SetUpdateChosenStockDayLine(true);
				gl_pTiingoDataSource->SetUpdateDayLine(true);
			}
			break;
		case WORLD_MARKET_TIINGO_PROCESS_DAYLINE_:
			if (!gl_pTiingoDataSource->IsUpdateDayLine() && !gl_pAlpacaDataSource->IsUpdateStockDayLine()) {
				gl_pWorldMarket->TaskProcessTiingoDayLine();
			}
			else {
				AddTask(WORLD_MARKET_TIINGO_PROCESS_DAYLINE_, gl_pWorldMarket->GetMarketCloseTime() + 10min); // 十分钟后继续
			}
			break;
		case WORLD_MARKET_ALPACA_INQUIRE_DAYlINE_:
			if (gl_pWorldMarket->GetMarketDate() == gl_pWorldMarket->GetCurrentTradeDate() && GetMarketTime() < local_seconds(19h)) {
				AddTask(WORLD_MARKET_ALPACA_INQUIRE_DAYlINE_, local_seconds(19h));
			}
			else { // 当日19时之后或者第二日交易时间前
				if (gl_pTiingoDataSource->IsUpdateStockSymbol()) {
					AddTask(WORLD_MARKET_ALPACA_INQUIRE_DAYlINE_, GetNextTime(GetMarketTime(), 0h, 1min, 0s));
				}
				else {
					gl_pAlpacaDataSource->SetUpdateStockDayLine(true);
				}
			}
			break;
		default:
			break;
		}
		return pTask->GetType();
	}
	return 0;
}

int CWorldMarket::ProcessCurrentImmediateTask() {
	ABSL_DCHECK(!m_marketImmediateTask.Empty());

	auto pTask = m_marketImmediateTask.GetTask();
	auto taskType = pTask->GetType();
	m_marketImmediateTask.DiscardCurrentTask();
	switch (taskType) {
	default:
		ABSL_DCHECK(0); // 错误的任务号
		break;
	}
	return pTask->GetType();
}

void CWorldMarket::TaskCreateTask() {
	chrono::hh_mm_ss<chrono::seconds> hms = toTodayClock(GetMarketTime());
	chrono::seconds seconds = hms.seconds();

	while (!IsMarketTaskEmpty()) DiscardCurrentMarketTask();

	// 系统初始化检查
	AddTask(WORLD_MARKET_CHECK_SYSTEM_READY_, local_seconds(1s));

	// 市场重置
	if (GetMarketTime() < gl_systemConfiguration.GetWorldMarketResettingTime()) {
		AddTask(WORLD_MARKET_RESET_, gl_systemConfiguration.GetWorldMarketResettingTime()); // 执行时间为170000之后
	}

	AddTask(WORLD_MARKET_UPDATE_DB_, GetNextTime(GetMarketTime(), 0h, 0min, 40s - seconds));// 更新股票简介数据库的任务
	AddTask(WORLD_MARKET_PROCESS_WEB_SOCKET_DATA_, GetMarketTime());
	AddTask(WORLD_MARKET_ALPACA_INQUIRE_DAYlINE_, GetNextTime(GetMarketTime(), 0h, 0min, 25s)); // 开始下载日线历史数据
	AddTask(WORLD_MARKET_TIINGO_INQUIRE_IEX_TOP_OF_BOOK_, GetNextTime(GetMarketTime(), 0h, 1min, 0s - seconds)); // Note:测试完后再允许
	AddTask(WORLD_MARKET_MONITOR_ALL_WEB_SOCKET_, GetNextTime(GetMarketTime(), 0h, 2min, 0s - seconds)); // 两分钟后开始监测WebSocket
	AddTask(WORLD_MARKET_CALCULATE_NASDAQ100_200MA_UPDOWN_RATE_, GetNextTime(GetMarketTime(), 0h, 3min, 0s - seconds)); // 三分钟计算Nasdaq100 200MA比率
	AddTask(WORLD_MARKET_TIINGO_INQUIRE_DAYlINE_, GetNextTime(GetMarketTime(), 1h, 0min, 20s)); // 开始下载日线历史数据
	//AddTask(WORLD_MARKET_TIINGO_PROCESS_DAYLINE_, GetNextTime(GetMarketTime(), 1h, 0min, 0s - seconds)); //todo: 一小时后处理Tiingo日线数据
	AddTask(WORLD_MARKET_CREATE_TASK_, local_seconds(24h)); // 重启市场任务的任务于每日零时执行
}

void CWorldMarket::TaskProcessWebSocketData() {
	if (!IsTimeToResetSystem(GetMarketTime())) {	// 下午五时重启系统，各数据库需要重新装入，故而此时不允许更新。
		ProcessWebSocketData();
		UpdateFinnhubStockFromWebSocket();
	}

	chrono::local_seconds lNextTime = GetNextSecond(GetMarketTime());
	if (IsTimeToResetSystem(lNextTime)) lNextTime = GetNextTime(GetResetTime(), 0h, 5min, 1s);
	AddTask(WORLD_MARKET_PROCESS_WEB_SOCKET_DATA_, lNextTime);
}

void CWorldMarket::TaskMonitorWebSocket() {
	AddTask(WORLD_MARKET_MONITOR_ALL_WEB_SOCKET_, GetNextTime(GetMarketTime(), 0h, 1min, 0s));

	if (!IsSystemReady()) return;

	gl_pFinnhubWebSocket->MonitorWebSocket(GetFinnhubWebSocketSymbols());
	gl_pTiingoCryptoWebSocket->MonitorWebSocket(gl_pDataContainerChosenWorldCrypto->GetSymbols());
	gl_pTiingoIEXWebSocket->MonitorWebSocket(gl_pDataContainerTiingoChosenStock->GetSymbols());
	gl_pTiingoForexWebSocket->MonitorWebSocket(gl_pDataContainerChosenWorldForex->GetSymbols());
	gl_pAlpacaIEXWebSocket->MonitorWebSocket(gl_pDataContainerTiingoChosenStock->GetSymbols());
}

void CWorldMarket::TaskResetMarket() {
	// 市场时间十七时重启系统
	ABSL_DCHECK(!m_fResettingMarket);
	ResetMarket();
	SetSystemReady(false);
	ABSL_DCHECK(!m_fResettingMarket);

	AddTask(WORLD_MARKET_CHECK_SYSTEM_READY_, GetMarketTime()); // 每次重置系统时，必须设置系统状态检查任务
}

bool CWorldMarket::TaskUpdateTiingoIndustry() {
	if (!gl_pFinnhubDataSource->IsUpdateStockProfile()) { // 更新tiingo stock profile与finnhub更新stock profile互斥
		if (m_jtUpdateTiingoIndustryDB.joinable()) {
			m_jtUpdateTiingoIndustryDB.request_stop();
			m_jtUpdateTiingoIndustryDB.join();
		}
		m_jtUpdateTiingoIndustryDB = std::jthread([this](std::stop_token st) {
			gl_systemMessage.SetWorldMarketSavingFunction("F profile");
			auto start = chrono::time_point_cast<chrono::milliseconds>(chrono::steady_clock::now());
			this->UpdateTiingoIndustry(st);
			auto end = chrono::time_point_cast<chrono::milliseconds>(chrono::steady_clock::now());
			if ((end - start).count() > 2000) {
				string s = std::format("Finnhub update Profile  Saving time: {:Ld}ms", (end - start).count());
				gl_systemMessage.PushInnerSystemInformationMessage(s);
			}
		});
		return true;
	}
	return false;
}

bool CWorldMarket::TaskUpdateSicIndustry() {
	if (!gl_pFinnhubDataSource->IsUpdateStockProfile()) {// 更新tiingo stock profile与finnhub更新stock profile互斥
		if (m_jtUpdateSicIndustryDB.joinable()) {
			m_jtUpdateSicIndustryDB.request_stop();
			m_jtUpdateSicIndustryDB.join();
		}
		m_jtUpdateSicIndustryDB = std::jthread([this](std::stop_token st) {
			gl_systemMessage.SetWorldMarketSavingFunction("F Sic Industry");
			this->UpdateSicIndustry();
		});
		return true;
	}
	return false;
}

bool CWorldMarket::TaskUpdateNaicsIndustry() {
	if (!gl_pFinnhubDataSource->IsUpdateStockProfile()) {// 更新tiingo stock profile与finnhub更新stock profile互斥
		if (m_jtUpdateNaicsIndustryDB.joinable()) {
			m_jtUpdateNaicsIndustryDB.request_stop();
			m_jtUpdateNaicsIndustryDB.join();
		}
		m_jtUpdateNaicsIndustryDB = std::jthread([this](std::stop_token st) {
			gl_systemMessage.SetWorldMarketSavingFunction("F Naics Industry");
			this->UpdateNaicsIndustry();
		});
		return true;
	}
	return false;
}

bool CWorldMarket::TaskRebuildTiingoStockSplitDB() {
	if (m_jtRebuildStockSplitDB.joinable()) {
		m_jtRebuildStockSplitDB.request_stop();
		m_jtRebuildStockSplitDB.join();
	}
	m_jtRebuildStockSplitDB = std::jthread([this](std::stop_token st) {
		gl_systemMessage.SetWorldMarketSavingFunction("T Rebuild Stock Split DB");
		this->RebuildTiingoStockSplitDB(st);
	});

	return true;
}

bool CWorldMarket::TaskRebuildTiingoIndustryRS() {
	if (m_jtRebuildTiingoIndustryRS.joinable()) {
		m_jtRebuildTiingoIndustryRS.request_stop();
		m_jtRebuildTiingoIndustryRS.join();
	}
	m_jtRebuildTiingoIndustryRS = std::jthread([this](std::stop_token st) {
		gl_systemMessage.SetWorldMarketSavingFunction("T Rebuild Industry RS");
		this->RebuildIndustryRS(st);
	});
	return true;
}

/////////////////////////////////////////////////////////////////////////////////////////
//
//	将Tiingo日线数据存入数据库．
//
// 无论是否执行了存储函数，都需要将下载的日线历史数据删除，这样能够节省内存的占用。由于实际存储功能使用线程模式实现，
// 故而其执行时间可能晚于主线程，导致主线程删除日线数据时出现同步问题。解决的方法是让工作线程独立删除存储后的日线数据，
// 主线程的删除函数只在不调用工作线程（无需存储日线数据）的情况下方才执行。
// Note:使用并行线程模式时，mySQL有时报告出现锁竞争，导致存储失败，故而暂时不使用并行线程模式。
//
//////////////////////////////////////////////////////////////////////////////////////////
int CWorldMarket::TaskUpdateTiingoStockDayLineDB(std::stop_token st) {
	CTiingoStockPtr pTiingoStock = nullptr;
	const size_t symbolSize = gl_pDataContainerTiingoStock->Size();
	int iUpdatedCount = 0;
	for (size_t i = 0; i < symbolSize; i++) {
		if (st.stop_requested()) break;
		pTiingoStock = gl_pDataContainerTiingoStock->GetStock(i);
		if (pTiingoStock->IsUpdateDayLineDB()) {
			//gl_BackgroundWorkingThread.Acquire(); // 最多允许GetMaxBackGroundWorkingThreadNumber()个线程同时执行更新日线数据库的任务。
			//gl_runtime.thread_executor()->post([pTiingoStock] {
			pTiingoStock->UpdateDayLineStartEndDate();
			pTiingoStock->SetUpdateDayLineDB(false); // 先设置标识，防止重入时重复更新。
			pTiingoStock->SetUpdateProfileDB(true);
			pTiingoStock->UpdateDayLineDB();
			pTiingoStock->UnloadDayLine();
			//gl_BackgroundWorkingThread.Release();
			//});
			iUpdatedCount++;
		}
	}
	return iUpdatedCount;
}

/////////////////////////////////////////////////////////////////////////////////////////
//
//	将Forex日线数据存入数据库．
//
// 无论是否执行了存储函数，都需要将下载的日线历史数据删除，这样能够节省内存的占用。由于实际存储功能使用线程模式实现，
// 故而其执行时间可能晚于主线程，导致主线程删除日线数据时出现同步问题。解决的方法是让工作线程独立删除存储后的日线数据，
// 主线程的删除函数只在不调用工作线程（无需存储日线数据）的情况下方才执行。
//
//
//////////////////////////////////////////////////////////////////////////////////////////
bool CWorldMarket::TaskUpdateForexDayLineDB(std::stop_token st) {
	bool fUpdated = false;
	CForexSymbolPtr pSymbol = nullptr;
	const size_t symbolSize = gl_pDataFinnhubForexSymbol->Size();

	//ABSL_DLOG(INFO) << "Finnhub forex dayLine\n";
	for (size_t i = 0; i < symbolSize; i++) {
		if (st.stop_requested()) break;
		if (gl_systemConfiguration.IsExitingSystem()) break;// 如果程序正在退出，则停止存储。
		pSymbol = gl_pDataFinnhubForexSymbol->GetItem(i);
		if (pSymbol->IsUpdateDayLineDB()) {
			pSymbol->SetUpdateDayLineDB(false);// Only call once
			if (pSymbol->GetDayLineSize() > 0) {
				if (pSymbol->HaveNewDayLineData()) {
					gl_runtime.thread_executor()->post([pSymbol] {
						gl_systemMessage.SetWorldMarketSavingFunction("F forex dayLine");
						auto start = chrono::time_point_cast<chrono::milliseconds>(chrono::steady_clock::now());
						pSymbol->UpdateDayLineDB();
						pSymbol->UpdateDayLineStartEndDate();
						pSymbol->SetUpdateProfileDB(true);
						pSymbol->UnloadDayLine();
						string str = pSymbol->GetSymbol();
						str += "日线资料存储完成";
						gl_systemMessage.PushDayLineInfoMessage(str);
						auto end = chrono::time_point_cast<chrono::milliseconds>(chrono::steady_clock::now());
						if ((end - start).count() > 2000) {
							string s = std::format("FFinnhub Update forex dayLine  Saving time: {:Ld}ms", (end - start).count());
							gl_systemMessage.PushInnerSystemInformationMessage(s);
						}
					});
					fUpdated = true;
				}
				else pSymbol->UnloadDayLine(); // 当无需执行存储函数时，这里还要单独卸载日线数据。因存储日线数据线程稍后才执行，故而不能在此统一执行删除函数。
			}
		}
	}

	return (fUpdated);
}

/////////////////////////////////////////////////////////////////////////////////////////
//
//
// 无论是否执行了存储函数，都需要将下载的日线历史数据删除，这样能够节省内存的占用。由于实际存储功能使用线程模式实现，
// 故而其执行时间可能晚于主线程，导致主线程删除日线数据时出现同步问题。解决的方法是让工作线程独立删除存储后的日线数据，
// 主线程的删除函数只在不调用工作线程（无需存储日线数据）的情况下方才执行。
//
//
//////////////////////////////////////////////////////////////////////////////////////////
bool CWorldMarket::TaskUpdateCryptoDayLineDB(std::stop_token st) {
	bool fUpdated = false;
	CFinnhubCryptoPtr pSymbol = nullptr;
	const size_t symbolSize = gl_pDataFinnhubCryptoSymbol->Size();

	//ABSL_DLOG(INFO) << "Finnhub Crypto dayLine\n";
	for (size_t i = 0; i < symbolSize; ++i) {
		if (st.stop_requested()) break;
		pSymbol = gl_pDataFinnhubCryptoSymbol->GetItem(i);
		if (pSymbol->IsUpdateDayLineDB()) {
			pSymbol->SetUpdateDayLineDB(false);
			if (pSymbol->GetDayLineSize() > 0) {
				if (pSymbol->HaveNewDayLineData()) {
					gl_runtime.thread_executor()->post([pSymbol] {
						gl_systemMessage.SetWorldMarketSavingFunction("F crypto dayLine");
						auto start = chrono::time_point_cast<chrono::milliseconds>(chrono::steady_clock::now());
						pSymbol->UpdateDayLineDB();
						string str2 = pSymbol->GetSymbol();
						str2 += "日线资料存储完成";
						gl_systemMessage.PushDayLineInfoMessage(str2);
						auto end = chrono::time_point_cast<chrono::milliseconds>(chrono::steady_clock::now());
						if ((end - start).count() > 2000) {
							string s = std::format("Finnhub update Crypto dayLine Saving time: {:Ld}ms", (end - start).count());
							gl_systemMessage.PushInnerSystemInformationMessage(s);
						}
					});
					fUpdated = true;
				}
				else pSymbol->UnloadDayLine(); // 当无需执行存储函数时，这里还要单独卸载日线数据。因存储日线数据线程稍后才执行，故而不能在此统一执行删除函数。
			}
		}
	}
	return fUpdated;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//
// Note 02/01/2005后，tiingo.com不再提供全部的IEX盘后数据，放弃使用。
// 如何处理当日数据的逻辑位于此函数中。
//
//
//
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////
void CWorldMarket::TaskCreateTiingoTradeDayDayLine() {
	gl_systemMessage.PushInnerSystemInformationMessage("process Tiingo IEX data");
	if (m_jtCreateTiingoTradeDayDayLineDB.joinable()) {
		m_jtCreateTiingoTradeDayDayLineDB.request_stop();
		m_jtCreateTiingoTradeDayDayLineDB.join();
	}
	m_jtCreateTiingoTradeDayDayLineDB = std::jthread([this](std::stop_token st) {
		gl_systemMessage.SetWorldMarketSavingFunction("T process IEX");
		gl_pDataContainerTiingoStock->BuildDayLine(st, gl_pWorldMarket->GetCurrentTradeDate());
		this->SetBuildTodayTiingoDayLine(false);
	});
}

//////////////////////////////////////////////////////////////////////////////////////////////////
//
// 处理tiingo日线数据。
//
//
//////////////////////////////////////////////////////////////////////////////////////////////////
void CWorldMarket::TaskProcessTiingoDayLine() {
	//if (gl_systemConfiguration.GetTiingoStockDayLineProcessedDate() >= GetCurrentTradeDate()) return; // 已更新完52WeekHighLow,不再自动更新。
	ABSL_DCHECK(!gl_pTiingoDataSource->IsUpdateDayLine());// 接收完日线数据后方可处理
	if (m_jtProcessTiingoDayLine.joinable()) {
		m_jtProcessTiingoDayLine.request_stop();
		m_jtProcessTiingoDayLine.join();
	}
	m_jtProcessTiingoDayLine = std::jthread([this](std::stop_token st) {
		gl_systemMessage.SetWorldMarketSavingFunction("T process Tiingo dayLine");
		gl_pDataContainerTiingoStock->TaskProcessTodayDayLine(st);
	});
}

void CWorldMarket::TaskPerSecond() {
	static int m_iCountDownPerMinute = 59;
	static int m_iCountDownPerHour = 3599;
	static int m_iCountDownPerDay = 3500 * 24 - 1;

	if (--m_iCountDownPerMinute < 0) { // 每分钟一次
		m_iCountDownPerMinute = 59;
	}
	if (--m_iCountDownPerHour < 0) { // 每小时一次
		ABSL_DCHECK(gl_systemConfiguration.GetTiingoHourLyRequestLimit() > 100);
		m_iCountDownPerHour = 3599;
	}
	if (--m_iCountDownPerDay < 0) { // 每天一次
		ABSL_DCHECK(gl_systemConfiguration.GetTiingoDailyRequestLimit() > 10000);
		m_iCountDownPerDay = 3600 * 24 - 1;
	}
}

bool CWorldMarket::UpdateEPSSurpriseDB(std::stop_token st) {
	const size_t stockSize = gl_pDataContainerFinnhubStock->Size();

	CFinnhubStockPtr pStock = nullptr;
	for (size_t l = 0; l < stockSize; ++l) {
		if (st.stop_requested()) break; // 如果程序正在退出，则停止存储。
		pStock = gl_pDataContainerFinnhubStock->GetItem(l);
		if (pStock->IsUpdateEPSSurpriseDB()) {
			pStock->SetUpdateEPSSurpriseDB(false);
			pStock->UpdateEPSSurpriseDB();
		}
	}

	return (true);
}

void CWorldMarket::UpdateSECFilingsDB(std::stop_token st) {
	const size_t stockSize = gl_pDataContainerFinnhubStock->Size();

	CFinnhubStockPtr pStock = nullptr;
	for (size_t l = 0; l < stockSize; ++l) {
		if (st.stop_requested()) break; // 如果程序正在退出，则停止存储。
		pStock = gl_pDataContainerFinnhubStock->GetItem(l);
		if (pStock->IsUpdateSECFilingsDB()) {
			pStock->SetUpdateSECFilingsDB(false);
			pStock->UpdateSECFilingsDB();
			pStock->ClearSECFilings(); // 存储完毕后清除数据，节省内存占用。
		}
	}
}

void CWorldMarket::TaskCalculateNasdaq100MA200UpDownRate() {
	if (!gl_pTiingoDataSource->IsUpdateDayLine()) {
		AddTask(WORLD_MARKET_CALCULATE_NASDAQ100_200MA_UPDOWN_RATE_, GetNextTime(GetMarketTime(), 0h, 10min, 0s)); // 十分钟继续计算Nasdaq100 200MA比率
		return;
	}
	if (m_jtCalculateNasdaq100.joinable()) {
		m_jtCalculateNasdaq100.request_stop();
		m_jtCalculateNasdaq100.join();
	}
	m_jtCalculateNasdaq100 = std::jthread([this](std::stop_token st) {
		this->LoadNasdaq100StocksDayLine(st).get();
		if (st.stop_requested()) return;
		this->CalculateNasdaq100StocksMA(200);
		if (st.stop_requested()) return;
		this->calculateNasdaq100MA200UpDownRate();
		gl_systemMessage.PushStockMarketInformationMessage("Nasdaq 100 200MA upDown rate calculated");
	});
}

concurrencpp::result<bool> CWorldMarket::LoadNasdaq100StocksDayLine(std::stop_token st) {
	try {
		m_vNasdaq100TiingoStock.clear();
		using namespace StockMarket;
		const auto& t = IndexNasdaq100{};
		auto db = gl_dbStockMarket.get();
		auto tx = sqlpp::start_transaction(db);
		auto rows = db(select(all_of(t)).from(t));
		for (const auto& row : rows) {
			if (st.stop_requested()) break;
			if (gl_pDataContainerTiingoStock->IsSymbol(string{ row.Symbol })) {
				auto pStock = gl_pDataContainerTiingoStock->GetStock(string{ row.Symbol });
				m_vNasdaq100TiingoStock.push_back(pStock);
			}
		}
		tx.commit();
	} catch (sqlpp::mysql::exception& e) {
		logErrorDatabaseException(typeid(*this).name(), "LoadNasdaq100StocksDayLine", e);
	} catch (const std::exception& e) {
		gl_systemMessage.PushInnerSystemInformationMessage("LoadNasdaq100StocksDayLine: " + string(e.what()));
	}

	vector<result<bool>> results;
	bool succeed = true;

	for (auto& pStock : m_vNasdaq100TiingoStock) {
		if (st.stop_requested()) break;
		gl_BackgroundWorkingThread.Acquire();
		auto result = gl_runtime.thread_executor()->submit([pStock] {
			if (!pStock->IsDayLineLoaded()) {
				pStock->LoadDayLineDB();
			}
			gl_BackgroundWorkingThread.Release();
			return true;
		});
		results.emplace_back(std::move(result));
	}
	for (auto& r : results) {
		//auto a = r.resolve();
		succeed &= co_await r;
	}

	co_return succeed;
}

void CWorldMarket::CalculateNasdaq100StocksMA(int length) const {
	for (auto& pStock : m_vNasdaq100TiingoStock) {
		if (pStock->IsDayLineLoaded()) {
			pStock->CalculateDayLineMA(length);
		}
	}
}

class upDownRate200MA {
public:
	chrono::local_days lDate;
	int Rate;
};

void CWorldMarket::calculateNasdaq100MA200UpDownRate() {
	vector<upDownRate200MA> vUpDownRate;

	auto lBeginDate = GetPrevDay(GetMarketDate(), 365); // 最多计算一年内的数据
	auto lCurrentDate = lBeginDate;
	auto lEndDate = GetMarketDate();
	while (lCurrentDate < lEndDate) {
		int iTotalStock = 0;
		int iAbove200MA = 0;
		for (auto& pStock : m_vNasdaq100TiingoStock) {
			auto pDayLine = pStock->GetDayLineAtDate(lCurrentDate);
			if (pDayLine != nullptr) {
				iTotalStock++;
				if (pDayLine->GetClose() > pDayLine->GetAverage(200)) iAbove200MA++;
			}
		}
		if (iTotalStock > 80) {
			upDownRate200MA upDown;
			upDown.lDate = lCurrentDate;
			upDown.Rate = iAbove200MA * 100 / iTotalStock;
			vUpDownRate.push_back(upDown);
		}
		lCurrentDate = GetNextDay(lCurrentDate);
	}

	if (!vUpDownRate.empty()) {
		if (vUpDownRate.at(vUpDownRate.size() - 1).lDate == GetMarketDate()) {
			if (vUpDownRate.at(vUpDownRate.size() - 1).Rate >= 80) {
				gl_systemMessage.PushStockMarketInformationMessage("Nasdaq 100 upDown rate > 80%");
			}
			if (vUpDownRate.at(vUpDownRate.size() - 1).Rate < 20) {
				gl_systemMessage.PushStockMarketInformationMessage("Nasdaq 100 upDown rate < 20%");
			}
		}
		string str = std::format("Nasdaq 100 200MA upDown rate calculated, current at {:d}", vUpDownRate.at(vUpDownRate.size() - 1).Rate);
		gl_systemMessage.PushStockMarketInformationMessage(str);
	}

	try {
		using namespace StockMarket;
		const auto& t = IndexNasdaq100_200MaUpdownRate{};
		auto db = gl_dbStockMarket.get();
		auto tx = sqlpp::start_transaction(db);
		auto multi_insert = insert_into(t).columns(t.Date, t.Rate);

		auto result = db(select(all_of(t)).from(t));
		int rows = result.size();
		if (rows > 0) {
			for (int i = 0; i < rows - 1; i++) {
				result.pop_front();
			}
			auto& row = result.front();
			lCurrentDate = toLocalDays(row.Date);
		}

		int nValues = 0;
		for (auto upDownRate : vUpDownRate) {
			if (upDownRate.lDate > lCurrentDate) {
				multi_insert.add_values(t.Date = toFormattedDate(upDownRate.lDate), t.Rate = upDownRate.Rate);
				nValues++;
			}
		}
		if (nValues > 0) db(multi_insert);
		tx.commit();
	} catch (sqlpp::mysql::exception& e) {
		logErrorDatabaseException(typeid(*this).name(), "calculateNasdaq100MA200UpDownRate", e);
	} catch (const std::exception& e) {
		gl_systemMessage.PushInnerSystemInformationMessage("calculateNasdaq100MA200UpDownRate: " + string(e.what()));
	}
}

void CWorldMarket::calculateStockYearHigherRate() {
}

bool CWorldMarket::TaskCheckMarketReady() {
	if (!IsSystemReady()) {
		if (!gl_pFinnhubDataSource->IsUpdateSymbol() && !gl_pFinnhubDataSource->IsUpdateForexExchange() && !gl_pFinnhubDataSource->IsUpdateForexSymbol()
			&& !gl_pFinnhubDataSource->IsUpdateCryptoExchange() && !gl_pFinnhubDataSource->IsUpdateCryptoSymbol()) {
			gl_systemMessage.PushInformationMessage("世界市场初始化完毕");
			SetSystemReady(true);
		}
	}
	if (!IsSystemReady()) {
		AddTask(WORLD_MARKET_CHECK_SYSTEM_READY_, GetNextSecond(GetMarketTime()));
	}
	return IsSystemReady();
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// 更新数据库的任务。由于更新数据库的任务可能比较耗时，故而此函数中的每项任务都采用线程模式执行，以免阻塞主线程。
/// Note: 目前使用的sqlpp11的sqlite3接口是线程安全的，故而在工作线程中直接调用数据库更新函数即可，无需担心线程安全问题。
///       不必采用互斥锁等同步机制来保护数据库访问。
///
///
///
///
////////////////////////////////////////////////////////////////////////////////////////////////////////////
void CWorldMarket::TaskUpdateWorldMarketDB() {
	if (gl_pDataContainerAlpacaStockSymbol->IsUpdateProfileDB()) {
		if (m_jtUpdateAlpacaStockDB.joinable()) {
			m_jtUpdateAlpacaStockDB.request_stop();
			m_jtUpdateAlpacaStockDB.join();
		}
		m_jtUpdateAlpacaStockDB = std::jthread([](std::stop_token st) {
			gl_pDataContainerAlpacaStockSymbol->UpdateProfileDB(st);
		});
	}

	if (gl_pDataContainerFinnhubCountry->GetLastTotalCountry() < gl_pDataContainerFinnhubCountry->GetTotalCountry()) { // 国家名称
		if (m_jtUpdateFinnhubIndustryDB.joinable()) {
			m_jtUpdateFinnhubIndustryDB.request_stop();
			m_jtUpdateFinnhubIndustryDB.join();
		}
		m_jtUpdateFinnhubIndustryDB = std::jthread([this](std::stop_token st) {
			gl_systemMessage.SetWorldMarketSavingFunction("F Country");
			gl_pDataContainerFinnhubCountry->UpdateDB(st);
		});
	}

	if (gl_pDataContainerFinnhubForexExchange->IsNeedUpdate()) { // ForexExchange
		if (m_jtUpdateFinnhubForexExchangeDB.joinable()) {
			m_jtUpdateFinnhubForexExchangeDB.request_stop();
			m_jtUpdateFinnhubForexExchangeDB.join();
		}
		m_jtUpdateFinnhubForexExchangeDB = std::jthread([](std::stop_token st) {
			gl_systemMessage.SetWorldMarketSavingFunction("F Forex Exchange");
			gl_pDataContainerFinnhubForexExchange->UpdateDB();
		});
	}

	if (gl_pDataFinnhubForexSymbol->IsUpdateProfileDB()) { // Forex symbol
		if (m_jtUpdateFinnhubForexSymbolDB.joinable()) {
			m_jtUpdateFinnhubForexSymbolDB.request_stop();
			m_jtUpdateFinnhubForexSymbolDB.join();
		}
		m_jtUpdateFinnhubForexSymbolDB = std::jthread([](std::stop_token st) {
			gl_systemMessage.SetWorldMarketSavingFunction("F Forex Symbol");
			gl_pDataFinnhubForexSymbol->UpdateProfileDB(st);
		});
	}

	if (gl_pDataContainerFinnhubCryptoExchange->IsNeedUpdate()) { // Crypto Exchange
		if (m_jtUpdateFinnhubCryptoExchangeDB.joinable()) {
			m_jtUpdateFinnhubCryptoExchangeDB.request_stop();
			m_jtUpdateFinnhubCryptoExchangeDB.join();
		}
		m_jtUpdateFinnhubCryptoExchangeDB = std::jthread([](std::stop_token st) {
			gl_systemMessage.SetWorldMarketSavingFunction("F Crypto Exchange");
			gl_pDataContainerFinnhubCryptoExchange->UpdateDB();
		});
	}

	if (gl_pDataFinnhubCryptoSymbol->IsUpdateProfileDB()) { // crypto symbol
		if (m_jtUpdateFinnhubCryptoSymbolDB.joinable()) {
			m_jtUpdateFinnhubCryptoSymbolDB.request_stop();
			m_jtUpdateFinnhubCryptoSymbolDB.join();
		}
		m_jtUpdateFinnhubCryptoSymbolDB = std::jthread([](std::stop_token st) {
			gl_systemMessage.SetWorldMarketSavingFunction("F Crypto symbol");
			gl_pDataFinnhubCryptoSymbol->UpdateProfileDB(st);
		});
	}

	if (gl_pDataContainerFinnhubStock->IsUpdateInsiderTransactionDB()) { // Insider Transaction
		if (m_jtUpdateFinnhubInsiderTransactionDB.joinable()) {
			m_jtUpdateFinnhubInsiderTransactionDB.request_stop();
			m_jtUpdateFinnhubInsiderTransactionDB.join();
		}
		m_jtUpdateFinnhubInsiderTransactionDB = std::jthread([](std::stop_token st) {
			gl_systemMessage.SetWorldMarketSavingFunction("F Insider Transaction");
			auto start = chrono::time_point_cast<chrono::milliseconds>(chrono::steady_clock::now());
			gl_pDataContainerFinnhubStock->UpdateInsiderTransactionDB(st);
			auto end = chrono::time_point_cast<chrono::milliseconds>(chrono::steady_clock::now());
			if ((end - start).count() > 5000) {
				string s = std::format("Finnhub insider transaction Saving time: {:Ld}ms", (end - start).count());
				gl_systemMessage.PushInnerSystemInformationMessage(s);
			}
		});
	}

	if (gl_pDataContainerFinnhubStock->IsUpdateInsiderSentimentDB()) { // Insider Sentiment
		if (m_jtUpdateFinnhubInsiderSentimentDB.joinable()) {
			m_jtUpdateFinnhubInsiderSentimentDB.request_stop();
			m_jtUpdateFinnhubInsiderSentimentDB.join();
		}
		m_jtUpdateFinnhubInsiderSentimentDB = std::jthread([](std::stop_token st) {
			gl_systemMessage.SetWorldMarketSavingFunction("F Insider Sentiment");
			gl_pWorldMarket->UpdateInsiderSentimentDB(st);
		});
	}

	if (gl_pDataContainerFinnhubStock->IsUpdateDayLineDB()) { // stock dayLine
		if (m_jtUpdateFinnhubStockDayLineDB.joinable()) {
			m_jtUpdateFinnhubStockDayLineDB.request_stop();
			m_jtUpdateFinnhubStockDayLineDB.join();
		}
		m_jtUpdateFinnhubStockDayLineDB = std::jthread([](std::stop_token st) {
			gl_systemMessage.SetWorldMarketSavingFunction("F Stock dayLine");
			gl_pWorldMarket->UpdateFinnhubStockDayLineDB(st);
		});
	}

	if (gl_pDataContainerFinnhubEconomicCalendar->IsUpdateDB()) { // Economic Calendar
		if (m_jtUpdateFinnhubEconomicCalendarDB.joinable()) {
			m_jtUpdateFinnhubEconomicCalendarDB.request_stop();
			m_jtUpdateFinnhubEconomicCalendarDB.join();
		}
		m_jtUpdateFinnhubEconomicCalendarDB = std::jthread([](std::stop_token st) {
			gl_systemMessage.SetWorldMarketSavingFunction("F Economic calendar");
			gl_pDataContainerFinnhubEconomicCalendar->UpdateDB();
		});
	}

	if (gl_pDataContainerFinnhubStock->IsUpdateCompanyNewsDB()) { // Company News
		if (m_jtUpdateFinnhubCompanyNewsDB.joinable()) {
			m_jtUpdateFinnhubCompanyNewsDB.request_stop();
			m_jtUpdateFinnhubCompanyNewsDB.join();
		}
		m_jtUpdateFinnhubCompanyNewsDB = std::jthread([](std::stop_token st) {
			gl_systemMessage.SetWorldMarketSavingFunction("F News");
			gl_pWorldMarket->UpdateCompanyNewsDB(st);
		});
	}

	if (gl_pDataContainerFinnhubStock->IsUpdateEPSSurpriseDB()) { // stock EPS surprise
		if (m_jtUpdateFinnhubEPSSurpriseDB.joinable()) {
			m_jtUpdateFinnhubEPSSurpriseDB.request_stop();
			m_jtUpdateFinnhubEPSSurpriseDB.join();
		}
		m_jtUpdateFinnhubEPSSurpriseDB = std::jthread([](std::stop_token st) {
			gl_systemMessage.SetWorldMarketSavingFunction("F EPS surprise");
			gl_pWorldMarket->UpdateEPSSurpriseDB(st);
		});
	}

	if (gl_pDataContainerFinnhubStock->IsUpdateSECFilingsDB()) { // stock EPS surprise
		if (m_jtUpdateSECFilingsDB.joinable()) {
			m_jtUpdateSECFilingsDB.request_stop();
			m_jtUpdateSECFilingsDB.join();
		}
		m_jtUpdateSECFilingsDB = std::jthread([](std::stop_token st) {
			gl_systemMessage.SetWorldMarketSavingFunction("F SEC filings");
			gl_pWorldMarket->UpdateSECFilingsDB(st);
		});
	}

	// Tiingo部分
	if (!gl_pWorldMarket->IsDeleteTiingoDelistedStock()) {
		if (gl_pDataContainerTiingoStock->IsUpdateProfileDB()) { // Tiingo Stock profile,此更新需要与更新TiingoDelistedStock互斥
			if (m_jtUpdateTiingoStockProfileDB.joinable()) {
				m_jtUpdateTiingoStockProfileDB.request_stop();
				m_jtUpdateTiingoStockProfileDB.join();
			}
			m_jtUpdateTiingoStockProfileDB = std::jthread([](std::stop_token st) {
				gl_systemMessage.SetWorldMarketSavingFunction("T profile");
				auto start = chrono::time_point_cast<chrono::milliseconds>(chrono::steady_clock::now());
				gl_pDataContainerTiingoStock->UpdateProfileDB(st);
				auto end = chrono::time_point_cast<chrono::milliseconds>(chrono::steady_clock::now());
				if ((end - start).count() > 5000) {
					string s = std::format("Tiingo stock Saving time: {:Ld}ms", (end - start).count());
					gl_systemMessage.PushInnerSystemInformationMessage(s);
				}
			});
		}
	}

	if (gl_pDataContainerTiingoCryptoSymbol->IsUpdateProfileDB()) { // Tiingo crypto symbol
		if (m_jtUpdateTiingoCryptoSymbolDB.joinable()) {
			m_jtUpdateTiingoCryptoSymbolDB.request_stop();
			m_jtUpdateTiingoCryptoSymbolDB.join();
		}
		m_jtUpdateTiingoCryptoSymbolDB = std::jthread([](std::stop_token st) {
			gl_systemMessage.SetWorldMarketSavingFunction("T crypto symbol");
			gl_pDataContainerTiingoCryptoSymbol->UpdateDB(st);
		});
	}

	if (gl_pDataContainerTiingoFundamentalDefinition->IsUpdateDB()) { // Tiingo crypto symbol
		if (m_jtUpdateTiingoFundamentalDefinitionDB.joinable()) {
			m_jtUpdateTiingoFundamentalDefinitionDB.request_stop();
			m_jtUpdateTiingoFundamentalDefinitionDB.join();
		}
		m_jtUpdateTiingoFundamentalDefinitionDB = std::jthread([](std::stop_token st) {
			gl_systemMessage.SetWorldMarketSavingFunction("T definition");
			gl_pDataContainerTiingoFundamentalDefinition->UpdateDB(st);
		});
	}

	if (gl_pDataContainerTiingoStock->IsUpdateFinancialStateDB()) {
		if (m_jtUpdateTiingoFinancialStateDB.joinable()) {
			m_jtUpdateTiingoFinancialStateDB.request_stop();
			m_jtUpdateTiingoFinancialStateDB.join();
		}
		m_jtUpdateTiingoFinancialStateDB = std::jthread([](std::stop_token st) {
			gl_systemMessage.SetWorldMarketSavingFunction("T financial state");
			auto start = chrono::time_point_cast<chrono::milliseconds>(chrono::steady_clock::now());
			gl_pDataContainerTiingoStock->UpdateFinancialStateDB(st);
			auto end = chrono::time_point_cast<chrono::milliseconds>(chrono::steady_clock::now());
			if ((end - start).count() > 5000) {
				string s = std::format("Tiingo Financial statement Saving time: {:Ld}ms", (end - start).count());
				gl_systemMessage.PushInnerSystemInformationMessage(s);
			}
		});
	}

	static bool s_bUpdatingTiingoStockDayLine = false;
	if (gl_pDataContainerTiingoStock->IsUpdateDayLineDB() && !s_bUpdatingTiingoStockDayLine) {
		s_bUpdatingTiingoStockDayLine = true;
		if (m_jtUpdateTiingoStockDayLineDB.joinable()) {
			m_jtUpdateTiingoStockDayLineDB.request_stop();
			m_jtUpdateTiingoStockDayLineDB.join();
		}
		m_jtUpdateTiingoStockDayLineDB = std::jthread([this](std::stop_token st) {
			gl_systemMessage.SetWorldMarketSavingFunction("T stock dayline");
			auto start = chrono::time_point_cast<chrono::milliseconds>(chrono::steady_clock::now());
			auto iUpdatedCount = TaskUpdateTiingoStockDayLineDB(st);
			SetDayLineSaved(GetDayLineSaved() + iUpdatedCount);
			auto end = chrono::time_point_cast<chrono::milliseconds>(chrono::steady_clock::now());
			if ((end - start).count() > 5000) {
				string s = std::format("{:d} Tiingo Stock dayLine Saving time: {:Ld}ms", iUpdatedCount, (end - start).count());
				gl_systemMessage.PushInnerSystemInformationMessage(s);
			}
			s_bUpdatingTiingoStockDayLine = false;
		});
	}

	if (gl_pDataContainerTiingoChosenStock->IsUpdateDB()) {
		if (m_jtUpdateTiingoChosenStockDB.joinable()) {
			m_jtUpdateTiingoChosenStockDB.request_stop();
			m_jtUpdateTiingoChosenStockDB.join();
		}
		m_jtUpdateTiingoChosenStockDB = std::jthread([](std::stop_token st) {
			gl_pDataContainerTiingoChosenStock->UpdateDB(st);
			gl_pDataContainerTiingoChosenStock->SetUpdateDB(false);
		});
	}

	if (IsBuildTodayTiingoDayLine()) {
		gl_pWorldMarket->TaskCreateTiingoTradeDayDayLine();
	}

	if (gl_pDataFinnhubForexSymbol->IsUpdateDayLineDB()) {
		if (m_jtUpdateForexDayLineDB.joinable()) {
			m_jtUpdateForexDayLineDB.request_stop();
			m_jtUpdateForexDayLineDB.join();
		}
		m_jtUpdateForexDayLineDB = std::jthread([this](std::stop_token st) {
			TaskUpdateForexDayLineDB(st); // 这个函数内部继续生成工作线程
		});
	}

	if (gl_pDataFinnhubCryptoSymbol->IsUpdateDayLineDB()) {
		if (m_jtUpdateCryptoDayLineDB.joinable()) {
			m_jtUpdateCryptoDayLineDB.request_stop();
			m_jtUpdateCryptoDayLineDB.join();
		}
		m_jtUpdateCryptoDayLineDB = std::jthread([this](std::stop_token st) {
			this->TaskUpdateCryptoDayLineDB(st); // 这个函数内部继续生成工作线程
		});
	}

	if (!gl_pFinnhubDataSource->IsUpdateSymbol() && gl_pDataContainerFinnhubStock->IsUpdateProfileDB()) { // stock profile
		static bool s_running = false;
		if (!s_running) {
			s_running = true;
			if (m_jtUpdateFinnhubStockProfileDB.joinable()) {
				m_jtUpdateFinnhubStockProfileDB.request_stop();
				m_jtUpdateFinnhubStockProfileDB.join();
			}
			m_jtUpdateFinnhubStockProfileDB = std::jthread([](std::stop_token st) {
				gl_systemMessage.SetWorldMarketSavingFunction("F stock profile");
				gl_pDataContainerFinnhubStock->UpdateProfileDB(st);
				s_running = false;
			});
		}
	}

	if (gl_finnhubInaccessibleExchange.IsUpdateDB()) { // 更新禁止访问证券交易所名单
		if (m_jtUpdateFinnhubInaccessibleExchangeDB.joinable()) {
			m_jtUpdateFinnhubInaccessibleExchangeDB.request_stop();
			m_jtUpdateFinnhubInaccessibleExchangeDB.join();
		}
		m_jtUpdateFinnhubInaccessibleExchangeDB = std::jthread([](std::stop_token st) {
			gl_finnhubInaccessibleExchange.UpdateDB();
			gl_finnhubInaccessibleExchange.SetUpdateDB(false);
		});
	}

	if (gl_tiingoInaccessibleStock.IsUpdateDB()) { // 更新禁止访问证券交易所名单
		if (m_jtUpdateTiingoInaccessibleStockDB.joinable()) {
			m_jtUpdateTiingoInaccessibleStockDB.request_stop();
			m_jtUpdateTiingoInaccessibleStockDB.join();
		}
		m_jtUpdateTiingoInaccessibleStockDB = std::jthread([](std::stop_token st) {
			gl_tiingoInaccessibleStock.UpdateDB();
			gl_tiingoInaccessibleStock.SetUpdateDB(false);
		});
	}

	chrono::local_seconds lNextTime = GetNextTime(GetMarketTime(), 0h, 1min, 0s);
	if (IsTimeToResetSystem(lNextTime)) lNextTime = GetResetTime() + 5min + 10s;
	ABSL_DCHECK(!IsTimeToResetSystem(lNextTime));// 重启系统时各数据库需要重新装入，故而此时不允许更新数据库。
	AddTask(WORLD_MARKET_UPDATE_DB_, lNextTime); // 每五分钟更新一次
}

bool CWorldMarket::UpdateFinnhubStockDayLineDB(std::stop_token st) {
	for (size_t i = 0; i < gl_pDataContainerFinnhubStock->Size(); i++) {
		if (st.stop_requested()) break; // 如果程序正在退出，则停止存储。
		const CFinnhubStockPtr pStock = gl_pDataContainerFinnhubStock->GetItem(i);
		pStock->UpdateDayLineDB();
	}
	return true;
}

bool CWorldMarket::UpdateCompanyNewsDB(std::stop_token st) {
	for (size_t l = 0; l < gl_pDataContainerFinnhubStock->Size(); l++) {
		if (st.stop_requested()) break; // 如果程序正在退出，则停止存储。
		const auto pStock = gl_pDataContainerFinnhubStock->GetItem(l);
		if (pStock->IsUpdateCompanyNewsDB()) {
			pStock->UpdateCompanyNewsDB();
			pStock->ClearCompanyNews();
			pStock->SetUpdateCompanyNewsDB(false);
		}
	}

	return (true);
}

bool CWorldMarket::UpdateInsiderSentimentDB(std::stop_token st) {
	for (size_t i = 0; i < gl_pDataContainerFinnhubStock->Size(); i++) {
		if (st.stop_requested()) break; // 如果程序正在退出，则停止存储。
		const CFinnhubStockPtr pStock = gl_pDataContainerFinnhubStock->GetItem(i);
		if (pStock->IsUpdateInsiderSentimentDB()) {
			pStock->SetUpdateInsiderSentimentDB(false);
			if (pStock->HaveInsiderSentiment()) {
				pStock->UpdateInsiderSentimentDB();
				pStock->ClearInsiderSentiment();
			}
		}
	}
	return true;
}

bool CWorldMarket::UpdateTiingoIndustry(std::stop_token st) {
	// not implemented
	return false;
}

bool CWorldMarket::UpdateSicIndustry() {
	// not implemented
	return false;
}

bool CWorldMarket::UpdateNaicsIndustry() {
	// not implemented
	return false;
}

void CWorldMarket::RebuildEPSSurprise() {
	gl_pDataContainerFinnhubStock->ResetEPSSurprise();
	gl_pFinnhubDataSource->SetUpdateEPSSurprise(true);
}

void CWorldMarket::RebuildPeer() {
	gl_pDataContainerFinnhubStock->ResetPeer();
	gl_pFinnhubDataSource->SetUpdatePeer(true);
}

void CWorldMarket::RebuildFinnhubStockProfile() {
	gl_pDataContainerFinnhubStock->ResetStockProfile();
	gl_pFinnhubDataSource->SetUpdateStockProfile(true);
}

void CWorldMarket::RebuildTiingoStockSplitDB(std::stop_token st) {
	for (size_t index = 0; index < gl_pDataContainerTiingoStock->Size(); index++) {
		if (st.stop_requested()) break;
		auto pStock = gl_pDataContainerTiingoStock->GetStock(index);
		gl_BackgroundWorkingThread.Acquire();
		gl_runtime.thread_executor()->post([st, pStock] {
			pStock->RebuildStockSplitDB(st);
			pStock->SetUpdateProfileDB(true);
			gl_BackgroundWorkingThread.Release();
		});
	}
}

void CWorldMarket::UpdateTiingoStockDayLine(local_days startDate) {
	for (size_t index = 0; index < gl_pDataContainerTiingoStock->Size(); index++) {
		auto pStock = gl_pDataContainerTiingoStock->GetStock(index);
		if (pStock->GetDayLineEndDate() > startDate) {
			pStock->SetDayLineEndDate(startDate);
			pStock->SetUpdateDayLine(true);
		}
	}
	gl_pTiingoDataSource->SetUpdateChosenStockDayLine(true);
	if (gl_systemConfiguration.IsPaidTypeTiingoAccount()) {
		gl_pTiingoDataSource->SetUpdateDayLine(true);
	}
	gl_pAlpacaDataSource->SetUpdateStockDayLine(true);
}

void CWorldMarket::UpdateTiingoAllStockDayLine() {
	for (size_t index = 0; index < gl_pDataContainerTiingoStock->Size(); index++) {
		auto pStock = gl_pDataContainerTiingoStock->GetStock(index);
		pStock->SetDayLineEndDate(chrono::local_days(1980y / 01 / 01)); // 从1980年开始更新日线数据
		pStock->SetUpdateDayLine(true);
	}
	gl_pTiingoDataSource->SetUpdateChosenStockDayLine(true);
	gl_pTiingoDataSource->SetUpdateDayLine(true);
}

void CWorldMarket::RebuildIndustryRS(std::stop_token st) {
	BuildIndustry();
	if (st.stop_requested()) return;
	CalculateIndustryTotalValue();
}

void CWorldMarket::BuildIndustry() {
	for (size_t index = 0; index < 1000; index++) {
		m_aTiingoIndustryCode[index].clear();
	}
	for (size_t index = 0; index < gl_pDataContainerTiingoStock->Size(); index++) {
		auto pStock = gl_pDataContainerTiingoStock->GetStock(index);
		auto sicCode = pStock->GetSicCode() / 10;
		if (sicCode != 0) {
			m_aTiingoIndustryCode[sicCode].push_back(pStock);
		}
	}
}

void CWorldMarket::CalculateIndustryTotalValue() {
	for (const auto& vStocks : m_aTiingoIndustryCode) {
		CalculateStockTotalValue(vStocks);
	}
}

struct dayLineValue {
	chrono::local_days lDate;
	double dTotalValue;
};

using dayLineValuePtr = std::shared_ptr<dayLineValue>;

///////////////////////////////////////////////////////////////////////////////////////////////////
///
/// 计算某一行业的每日总市值。
///
///Todo:: 目前仅支持SIC行业分类。
///
////////////////////////////////////////////////////////////////////////////////////////////////////
void CWorldMarket::CalculateStockTotalValue(const vector<CTiingoStockPtr>& vStocks) {
	vector<dayLineValuePtr> vDayLineValue;

	for (const auto& pStock : vStocks) {
		if (!pStock->IsDayLineLoaded()) pStock->LoadDayLineDB();
	}
	size_t totalDayLineSize = 0;
	for (const auto& pStock : vStocks) {
		totalDayLineSize += pStock->GetDayLineSize();
	}
	vDayLineValue.resize(totalDayLineSize + 128);
	for (const auto& pStock : vStocks) {
		CFinnhubStockPtr pFinnhubStock = gl_pDataContainerFinnhubStock->GetItem(pStock->GetSymbol());
		if (pFinnhubStock != nullptr) { // 如果没有对应的Finnhub股票资料，则无法计算总市值
			const double shareOutstanding = pFinnhubStock->GetShareOutstanding() * 1000000;
			for (size_t index = 0; index < pStock->GetDayLineSize(); index++) {
				auto dayLine = pStock->GetDayLine(index);
				dayLineValuePtr pValue = make_shared<dayLineValue>();
				pValue->lDate = dayLine->GetDate();
				pValue->dTotalValue = dayLine->GetClose() * shareOutstanding / dayLine->GetRatio();
				vDayLineValue.push_back(pValue);
			}
		}
		else {
			string str = "无法计算 ";
			str += pStock->GetSymbol();
			str += " 的行业总市值，因找不到对应的Finnhub股数";
			gl_systemMessage.PushErrorMessage(str);
		}
	}
	ranges::sort(vDayLineValue, [](const dayLineValuePtr& p1, const dayLineValuePtr& p2) { return p1->lDate < p2->lDate; });

	vector<dayLineValuePtr> vResultValue;
	size_t index = 0;
	while (index < vDayLineValue.size()) {
		auto pValue2 = make_shared<dayLineValue>();
		double value = 0.0;
		const auto& pValue = vDayLineValue[index];
		auto date = pValue->lDate;
		pValue2->lDate = pValue->lDate;
		do {
			value += pValue->dTotalValue;
			index++;
		} while (index < vDayLineValue.size() - 1 && vDayLineValue[index + 1]->lDate == date);
		pValue2->dTotalValue = value;
	}
}

void CWorldMarket::TaskMainTainTiingoDayLineDB() {
	//Todo: do nothing now, just to keep the Tiingo dayLine DB alive
}

void CWorldMarket::RebuildStockDayLineDB() {
	gl_pDataContainerFinnhubStock->ResetDayLine();
	gl_pFinnhubDataSource->SetUpdateStockProfile(true);
}

/// <summary>
/// Finnhub WebSocket的免费账户最多只能发送50个证券的数据
/// </summary>
vector<string> CWorldMarket::GetFinnhubWebSocketSymbols() {
	vector<string> vSymbol;

	vector<string> vSymbolTemp = gl_pDataContainerTiingoChosenStock->GetSymbols();
	for (const auto& symbol : vSymbolTemp) {
		vSymbol.push_back(symbol);
	}

	vSymbolTemp = gl_pDataContainerChosenWorldForex->GetSymbols();
	for (const auto& symbol : vSymbolTemp) {
		vSymbol.push_back(symbol);
	}

	vSymbolTemp = gl_pDataContainerChosenWorldCrypto->GetSymbols();
	for (const auto& symbol : vSymbolTemp) {
		vSymbol.push_back(symbol);
	}

	return vSymbol;
}

/// <summary>
/// // 停止WebSocket。此函数等待其停止后方返回。是系统退出前的准备工作。
/// 这里直接调用Disconnect(),
/// </summary>
void CWorldMarket::DisconnectAllWebSocket() {
	//本函数只在系统退出时调用
	//ABSL_DCHECK(gl_systemConfiguration.IsExitingSystem()); 
	if (gl_systemConfiguration.IsUsingFinnhubWebSocket() && gl_pFinnhubWebSocket) gl_pFinnhubWebSocket->Disconnect();
	if (gl_systemConfiguration.IsUsingTiingoIEXWebSocket() && gl_pTiingoIEXWebSocket) gl_pTiingoIEXWebSocket->Disconnect();
	if (gl_systemConfiguration.IsUsingTiingoCryptoWebSocket() && gl_pTiingoCryptoWebSocket) gl_pTiingoCryptoWebSocket->Disconnect();
	if (gl_systemConfiguration.IsUsingTiingoForexWebSocket() && gl_pTiingoForexWebSocket) gl_pTiingoForexWebSocket->Disconnect();
	if (gl_systemConfiguration.IsUsingAlpacaIEXWebSocket() && gl_pAlpacaIEXWebSocket) gl_pAlpacaIEXWebSocket->Disconnect();
}

void CWorldMarket::ProcessWebSocketData() {
	if (gl_pFinnhubWebSocket->DataSize() > 0) ProcessFinnhubWebSocketData();
	if (gl_pTiingoIEXWebSocket->DataSize() > 0) ProcessTiingoIEXWebSocketData();
	if (gl_pTiingoCryptoWebSocket->DataSize() > 0) ProcessTiingoCryptoWebSocketData();
	if (gl_pTiingoForexWebSocket->DataSize() > 0) ProcessTiingoForexWebSocketData();
	if (gl_pAlpacaIEXWebSocket->DataSize() > 0) ProcessAlpacaIEXWebSocketData();
}

/*
void CWorldMarket::ProcessFinnhubWebSocketData() {
	const auto total = gl_pFinnhubWebSocket->DataSize();
	size_t iTotalDataSize = 0;
	for (size_t i = 0; i < total; i++) {
		const auto pString = gl_pFinnhubWebSocket->PopData();
		string strMessage = "Finnhub: ");
		strMessage += *pString;
		gl_systemMessage.PushWebSocketInfoMessage(strMessage);
		iTotalDataSize += pString->size();
		gl_pFinnhubWebSocket->ParseFinnhubWebSocketData(pString);
	}
	gl_systemMessage.SetProcessedFinnhubWebSocket(iTotalDataSize);
}


void CWorldMarket::ProcessTiingoIEXWebSocketData() {
	const auto total = gl_pTiingoIEXWebSocket->DataSize();
	size_t iTotalDataSize = 0;
	for (size_t i = 0; i < total; i++) {
		const auto pString = gl_pTiingoIEXWebSocket->PopData();
		string strMessage = "Tiingo IEX: ");
		strMessage += *pString;
		gl_systemMessage.PushWebSocketInfoMessage(strMessage);
		iTotalDataSize += pString->size();
		gl_pTiingoIEXWebSocket->ParseTiingoIEXWebSocketData(pString);
	}
	gl_systemMessage.SetProcessedTiingoIEXWebSocket(iTotalDataSize);
}

void CWorldMarket::ProcessTiingoCryptoWebSocketData() {
	const auto total = gl_pTiingoCryptoWebSocket->DataSize();

	size_t iTotalDataSize = 0;
	for (size_t i = 0; i < total; i++) {
		const auto pString = gl_pTiingoCryptoWebSocket->PopData();
		string strMessage = "Tiingo Crypto: ");
		strMessage += *pString;
		gl_systemMessage.PushWebSocketInfoMessage(strMessage);
		iTotalDataSize += pString->size();
		gl_pTiingoCryptoWebSocket->ParseTiingoCryptoWebSocketData(pString);
	}
	gl_systemMessage.SetProcessedTiingoCryptoWebSocket(iTotalDataSize);
}

void CWorldMarket::ProcessTiingoForexWebSocketData() {
	const auto total = gl_pTiingoForexWebSocket->DataSize();
	size_t iTotalDataSize = 0;
	for (size_t i = 0; i < total; i++) {
		const auto pString = gl_pTiingoForexWebSocket->PopData();
		string strMessage = "Tiingo Forex: ");
		strMessage += *pString;
		gl_systemMessage.PushWebSocketInfoMessage(strMessage);
		iTotalDataSize += pString->size();
		gl_pTiingoForexWebSocket->ParseTiingoForexWebSocketData(pString);
	}
	gl_systemMessage.SetProcessedTiingoForexWebSocket(iTotalDataSize);
}*/

void CWorldMarket::ProcessFinnhubWebSocketData() {
	ProcessWebSocketDataGeneric(
		gl_pFinnhubWebSocket,
		"Finnhub: ",
		[](const size_t size) { gl_systemMessage.SetProcessedFinnhubWebSocket(size); });
}

void CWorldMarket::ProcessTiingoIEXWebSocketData() {
	ProcessWebSocketDataGeneric(
		gl_pTiingoIEXWebSocket,
		"Tiingo IEX: ",
		[](const size_t size) { gl_systemMessage.SetProcessedTiingoIEXWebSocket(size); }
	);
}

void CWorldMarket::ProcessTiingoCryptoWebSocketData() {
	ProcessWebSocketDataGeneric(
		gl_pTiingoCryptoWebSocket,
		"Tiingo Crypto: ",
		[](const size_t size) { gl_systemMessage.SetProcessedTiingoCryptoWebSocket(size); }
	);
}

void CWorldMarket::ProcessTiingoForexWebSocketData() {
	ProcessWebSocketDataGeneric(
		gl_pTiingoForexWebSocket,
		"Tiingo Forex: ",
		[](const size_t size) { gl_systemMessage.SetProcessedTiingoForexWebSocket(size); }
	);
}

void CWorldMarket::ProcessAlpacaIEXWebSocketData() {
	ProcessWebSocketDataGeneric(
		gl_pAlpacaIEXWebSocket,
		"Alpaca IEX: ",
		[](const size_t size) { gl_systemMessage.SetProcessedAlpacaIEXWebSocket(size); }
	);
}

/// <summary>
/// 更新证券的实时信息
/// 目前只使用IEX和Crypto的数据，其他数据抛弃掉
/// </summary>
/// <returns></returns>
void CWorldMarket::UpdateFinnhubStockFromWebSocket() {
	auto total = gl_SystemData.GetTiingoIEXSocketSize();
	for (size_t i = 0; i < total; i++) {
		const CTiingoIEXSocketPtr pIEXData = gl_SystemData.PopTiingoIEXSocket();
		UpdateFinnhubStockFromTiingoIEXSocket(pIEXData);
		gl_systemMessage.SetCurrentTiingoWebSocketIEX(pIEXData->m_sSymbol);
	}

	total = gl_SystemData.GetTiingoCryptoSocketSize();
	for (size_t i = 0; i < total; i++) {
		const CTiingoCryptoSocketPtr pCryptoData = gl_SystemData.PopTiingoCryptoSocket();
		gl_systemMessage.SetCurrentTiingoWebSocketCrypto(pCryptoData->m_sSymbol);
	}

	total = gl_SystemData.GetTiingoForexSocketSize();
	for (size_t i = 0; i < total; i++) {
		const CTiingoForexSocketPtr pForexData = gl_SystemData.PopTiingoForexSocket();
		gl_systemMessage.SetCurrentTiingoWebSocketForex(pForexData->m_sSymbol);
	}

	total = gl_SystemData.GetFinnhubSocketSize();
	for (size_t i = 0; i < total; i++) {
		const CFinnhubSocketPtr pFinnhubData = gl_SystemData.PopFinnhubSocket();
		UpdateFinnhubStockFromFinnhubSocket(pFinnhubData);
		gl_systemMessage.SetCurrentFinnhubWebSocketStake(pFinnhubData->m_sSymbol);
	}
}

void CWorldMarket::UpdateFinnhubStockFromTiingoIEXSocket(const CTiingoIEXSocketPtr& pTiingoIEXbData) {
	if (gl_pDataContainerFinnhubStock->IsSymbol(pTiingoIEXbData->m_sSymbol)) {
		const CFinnhubStockPtr pStock = gl_pDataContainerFinnhubStock->GetItem(pTiingoIEXbData->m_sSymbol);
		pStock->SetActive(true);
		pStock->SetNew(pTiingoIEXbData->m_dLastPrice * 1000);
	}
}

void CWorldMarket::UpdateFinnhubStockFromFinnhubSocket(const CFinnhubSocketPtr& pFinnhubData) {
	if (gl_pDataContainerFinnhubStock->IsSymbol(pFinnhubData->m_sSymbol)) {
		const CFinnhubStockPtr pStock = gl_pDataContainerFinnhubStock->GetItem(pFinnhubData->m_sSymbol);
		pStock->SetActive(true);
		pStock->SetNew(pFinnhubData->m_dLastPrice * 1000);
	}
}

void CWorldMarket::UpdateMarketStatus(const CMarketStatusesPtr& pv) const {
	for (const auto& p : *pv) {
		m_pvMarketStatus->push_back(p);
	}
}

void CWorldMarket::UpdateMarketHoliday(const CMarketHolidaysPtr& pv) const {
	for (const auto& p : *pv) {
		m_pvMarketHoliday->push_back(p);
	}
}

void CWorldMarket::DeleteTiingoDelistedStock(std::stop_token st) {
	ABSL_DCHECK(gl_pDataContainerTiingoDelistedSymbol->Size() > 0);

	auto Size = gl_pDataContainerTiingoDelistedSymbol->Size();
	// 删除退市股票的日线和财经数据
	for (size_t index = 0; index < Size; index++) {
		if (st.stop_requested()) break;
		auto pTiingoDelistedStock = gl_pDataContainerTiingoDelistedSymbol->GetStock(index);
		ABSL_DCHECK(gl_pDataContainerTiingoStock->IsSymbol(pTiingoDelistedStock));
		DeleteTiingoDayLine(pTiingoDelistedStock); // 删除日线
		DeleteTiingoFinancialStatement(pTiingoDelistedStock); // 删除财经报告
	}

	RemoveDelistedTiingoStock();

	// 删除数据库中Tiingo的退市代码
	DeleteTiingoDelistedStocksFromDB();
}

void CWorldMarket::DeleteTiingoDayLine(const CTiingoStockPtr& pStock) {
	try {
		using namespace StockMarket;
		const auto& t = TiingoStockDayline{};

		auto db = gl_dbStockMarket.get();
		auto tx = start_transaction(db);

		db(delete_from(t).where(t.Symbol == pStock->GetSymbol()));
		tx.commit();
	} catch (sqlpp::mysql::exception& e) {
		logErrorDatabaseException(typeid(*this).name(), "Delete Tiingo Day Line", e);
	}
}

void CWorldMarket::DeleteTiingoFinancialStatement(const CTiingoStockPtr& pStock) {
	try {
		using namespace StockMarket;
		const auto& t = TiingoCompanyFinancialState{};
		auto db = gl_dbStockMarket.get();
		auto tx = start_transaction(db);

		db(sqlpp::delete_from(t).where(t.Symbol == pStock->GetSymbol()));
		tx.commit();
	} catch (sqlpp::mysql::exception& e) {
		logErrorDatabaseException(typeid(*this).name(), "Delete Tiingo Financial Statement", e);
	}
}

void CWorldMarket::RemoveDelistedTiingoStock() {
	ABSL_DCHECK(gl_pDataContainerTiingoDelistedSymbol->Size() > 0);
	CContainerTiingoStockPtr pSwap = gl_pDataContainerTiingoStock;
	CContainerTiingoStockPtr pTempContainerTiingoStock = make_shared<CContainerTiingoStock>();

	// 复制一份
	for (size_t i = 0; i < gl_pDataContainerTiingoStock->Size(); i++) {
		auto pTiingoStock = gl_pDataContainerTiingoStock->GetStock(i);
		pTempContainerTiingoStock->Add(pTiingoStock);
	}
	ABSL_DCHECK(pTempContainerTiingoStock->Size() == gl_pDataContainerTiingoStock->Size());

	gl_pDataContainerTiingoStock = pTempContainerTiingoStock; // 暂时使用此代码集
	pSwap->Reset(); // 清除旧代码集
	for (size_t i = 0; i < gl_pDataContainerTiingoStock->Size(); i++) {
		auto pStock = gl_pDataContainerTiingoStock->GetStock(i);
		if (!gl_pDataContainerTiingoDelistedSymbol->IsSymbol(pStock->GetSymbol())) {
			pSwap->Add(pStock);
		}
	}
	gl_pDataContainerTiingoStock = pSwap; // 使用清除了退市股票后的代码集
}

void CWorldMarket::DeleteTiingoDelistedStocksFromDB() {
	ABSL_DCHECK(gl_pDataContainerTiingoDelistedSymbol->Size() > 0);

	string symbol;
	using namespace StockMarket;
	const auto& t = TiingoStockProfile{};
	auto db = gl_dbStockMarket.get();
	auto tx = sqlpp::start_transaction(db);
	auto result = db(select(all_of(t)).from(t).order_by(t.ID.asc()));
	for (const auto& row : result) {
		symbol = row.Symbol.value();
		if (gl_pDataContainerTiingoDelistedSymbol->IsSymbol(symbol)) {
			db(sqlpp::delete_from(t).where(t.ID == row.ID));
		}
	}
	tx.commit();
}

bool CWorldMarket::IsTimeToResetSystem(local_seconds ls) {
	return (ls > GetPrevTime(GetResetTime(), 0h, 2min, 1s)) && (ls < GetNextTime(GetResetTime(), 0h, 5min, 1s));
}
