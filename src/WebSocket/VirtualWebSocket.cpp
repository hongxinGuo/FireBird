#include "pch.h"

#include "VirtualWebSocket.h"

#include "log.h"
#include "SystemConfiguration.h"
#include "SystemMessage.h"
#include "Thread.h"

using namespace std;

// 防止同时调用ConnectAndSendMessage()函数.ixWebSocket在调用start()函数时，会初始化MBedTLS库，而MBedTLS库在多线程环境下初始化时会出现问题，
// 导致程序崩溃。故此处使用信号量来防止同时调用ConnectAndSendMessage()函数。
static std::binary_semaphore s_semaphore{ 1 };

CVirtualWebSocket::CVirtualWebSocket() {
	m_iSubscriptionId = 0;
	m_HeartbeatTime = 0;
	m_url = "";
	m_vSymbol.resize(0);
	m_mapSymbol.clear();

	Reset();
}

CVirtualWebSocket::~CVirtualWebSocket() {
	if (IsOpen()) Disconnect();
}

void CVirtualWebSocket::Reset() {
	m_iSubscriptionId = 0;
}

void CVirtualWebSocket::TaskConnectAndSendMessage(const vector<string>& vSymbol) {
	if (!IsClosed()) { // 如果没有关闭，正处于其他状态中，则不再生成第二个连接
		ABSL_DLOG(INFO) << "WebSocket正在连接中，不再生成第二个连接\n";
		gl_dailyWebSocketLogger->info("{} WebSocket正在连接中，不再生成第二个连接", m_url);
		return;
	}
	ABSL_DLOG(INFO) << "TaskConnectAndSendMessage\n";
	gl_dailyWebSocketLogger->info("{} TaskConnectAndSendMessage", m_url);
	if (m_jtConnectAndSendMessage.joinable()) {
		m_jtConnectAndSendMessage.join();
	}
	m_jtConnectAndSendMessage = std::jthread([this, vSymbol]() {
		ConnectAndSendMessage(vSymbol);
	});
}

/////////////////////////////////////////////////////////////////////////////////////////////
//
// 联接并发送命令
//
// 防止同时调用ConnectAndSendMessage()函数.
// ixWebSocket在调用start()函数时，会初始化MBedTLS库，而MBedTLS库在多线程环境下初始化时会出现问题，
// 导致程序崩溃。故此处使用信号量来防止同时调用ConnectAndSendMessage()函数。
// 
/////////////////////////////////////////////////////////////////////////////////////////////
void CVirtualWebSocket::ConnectAndSendMessage(const vector<string>& vSymbol) {
	s_semaphore.acquire();
	AppendSymbol(vSymbol);
	Connect();
	//ABSL_DCHECK(!IsOpen()); // Connect调用Connecting,是异步的。
	while (!IsOpen()) {
		Sleep(1);
	}
	Send(m_vSymbol);
	s_semaphore.release();
}

void CVirtualWebSocket::AppendSymbol(const vector<string>& vSymbol) {
	for (auto& sSymbol : vSymbol) {
		if (!m_mapSymbol.contains(sSymbol)) {	// 新符号？
			AddSymbol(sSymbol);
		}
	}
}

bool CVirtualWebSocket::AddSymbol(const string& sSymbol) {
	if (IsSymbol(sSymbol)) return false;
	m_mapSymbol[sSymbol] = m_mapSymbol.size();
	m_vSymbol.push_back(sSymbol);
	return true;
}

bool CVirtualWebSocket::DeleteSymbol(const string& sSymbol) {
	if (!IsSymbol(sSymbol)) return false;

	m_vSymbol.erase(m_vSymbol.begin() + m_mapSymbol.at(sSymbol));
	m_mapSymbol.erase(sSymbol);
	return true;
}

void CVirtualWebSocket::ClearSymbol() {
	m_vSymbol.resize(0);
	m_mapSymbol.clear();
}

bool CVirtualWebSocket::IsIdle(time_t tPeriod) const {
	return GetUTCTime() > m_HeartbeatTime + tPeriod;
}

void CVirtualWebSocket::Connecting(const string& url, const ix::OnMessageCallback& callback, int iPingPeriod, bool fDeflate) {
	ix::SocketTLSOptions TLSOption;

	TLSOption.tls = true;
	m_webSocket.setTLSOptions(TLSOption);

	m_webSocket.setUrl(url);

	// Optional heart beat, sent every iPingPeriod seconds when there is not any traffic
	// to make sure that load balancers do not kill an idle connection.
	m_webSocket.setPingInterval(iPingPeriod);

	// Per message deflate connection is enabled by default. You can tweak its parameters or disable it
	//if (fDeflate) m_webSocket.disablePerMessageDeflate();

	// enable auto reconnecting
	const bool bEnabled = m_webSocket.isAutomaticReconnectionEnabled();
	if (!bEnabled) m_webSocket.enableAutomaticReconnection();

	// Setup a callback to be fired when a message or an event (open, close, error) is received
	m_webSocket.setOnMessageCallback(callback);

	// Now that our callback is setup, we can start our background thread and receive messages
	StartWebSocket();
	ABSL_DCHECK(!IsOpen()); // StartWebSocket()是异步的
}

void CVirtualWebSocket::MonitorWebSocket(bool fDataSourceError, bool fWebSocketOpened, const vector<string>& vSymbol) {
	if (fDataSourceError) { // 相关的DataSource出现错误
		if (IsOpen()) {
			TaskDisconnect();
		}
		return;
	}

	if (fWebSocketOpened) { // 接收web socket数据？
		if (IsError() || IsIdle()) { // 出现问题？
			if (IsOpen()) {
				gl_dailyWebSocketLogger->info("Error or Idle, close");
				TaskDisconnect(); // 如果出现问题时处于打开状态，则关闭之（为了随后的再打开）
			}
		}
		if (IsClosed()) {
			TaskConnectAndSendMessage(vSymbol);
			SetHeartbeatTime(GetUTCTime());
		}
	}
	else { // 关闭WebSocket?
		if (IsOpen()) {
			TaskDisconnect(); // 如果出现问题时处于打开状态，则关闭之（为了随后的再打开）
		}
	}
}

//////////////////////////////////////////////////////////////////////////////
//
// Disconnect()是同步的
//
/////////////////////////////////////////////////////////////////////////////
void CVirtualWebSocket::Disconnect() {
	m_iSubscriptionId = 0;
	StopWebSocket();	// stop()是同步的，执行完后socket已关闭。
}

void CVirtualWebSocket::TaskDisconnect() {
	if (m_jtDisConnect.joinable()) {
		m_jtDisConnect.join();
	}
	m_jtDisConnect = std::jthread([this](std::stop_token st) {
		this->GetShared()->Disconnect();
	});
}
