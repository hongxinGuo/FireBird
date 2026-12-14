////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// 东方财富日线历史数据。
///
/// 日线的申请格式为：https://push2his.eastmoney.com/api/qt/stock/kline/get?secid=1.601872&fields1=f1,f2,f3,f4,f5,f6&fields2=f51,f52,f53,f54,f55,f56,f57,f58,f59,f60,f61&klt=101&fqt=1&end=20250101&lmt=1000
/// 
/// 
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#include "pch.h"

#include <random>

#include "EastmoneyDayLineDataSource.h"
#include "ProductEastmoneyDayLine.h"
#include "SystemMessage.h"

#include "ChinaMarket.h"
#include "ContainerChinaStock.h"
#include "SystemConfiguration.h"
#include "VirtualWebProduct.h"
#include "ChinaStock.h"

using std::make_shared;
using namespace std;

CEastmoneyDayLineDataSource::CEastmoneyDayLineDataSource() {
	ABSL_DCHECK(gl_systemConfiguration.IsInitialized());
	m_fEnable = gl_systemConfiguration.IsUsingEastmoneyDayLineServer();
	m_strInquiryFunction = "";
	//m_strHeaders = "Referer:https://quote.eastmoney.com/\r\n\r\n";
	m_iMaxNormalInquireTime = 500;

	CEastmoneyDayLineDataSource::Reset();
}

bool CEastmoneyDayLineDataSource::Reset() {
	m_fUpdateDayLine = true;
	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///
// 抓取日线数据
//
// 为了防止与重启系统发生冲突，实际执行时间延后至09:30:01
//
//
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
bool CEastmoneyDayLineDataSource::GenerateInquiryMessage(const local_seconds& currentTime) {
	static int s_iSleep = 0;
	static int s_number = 0;
	std::random_device r;
	// Choose a random mean between 1 and 4
	std::default_random_engine e1(r());
	std::uniform_int_distribution<int> uniform_dist(1000, 4000);
	int mean = uniform_dist(e1);
	if (s_iSleep > 20 + s_number) {
		s_iSleep = 0;
		s_number = mean / 200;
		int time = 90000 + mean;
		m_PrevInquireTimePoint += milliseconds(time);
	}

	const auto llTickCount = GetTickCount();
	if (llTickCount < m_PrevInquireTimePoint + milliseconds(m_SuspendTime + m_InquiringTime + mean)) return false;
	// 先判断下次申请时间。出现网络错误时无视之，继续下次申请。
	if (!IsInquiring()) {
		m_PrevInquireTimePoint = llTickCount; // 只有当上一次申请结束后方调整计时基点，这样如果上一次申请超时结束后，保证尽快进行下一次申请。
	}

	if (gl_pChinaMarket->IsSystemReady() && gl_pDataContainerChinaStock->IsUpdateDayLine()
		&& gl_pChinaMarket->GetMarketTimeHMS().to_duration() > 9h + 30min) {
		if (!IsInquiring()) {
			s_iSleep++;
			GenerateDayLine();
			return true;
		}
	}
	return false;
}

bool CEastmoneyDayLineDataSource::GenerateDayLine() {
	const auto lStockSetSize = gl_pDataContainerChinaStock->Size();
	if (!IsInquiring() && IsUpdateDayLine()) {
		size_t lCurrentUpdateDayLinePos;
		CChinaStockPtr pStock;
		bool fFound = false;
		for (lCurrentUpdateDayLinePos = lStockSetSize - 1; lCurrentUpdateDayLinePos > 0; lCurrentUpdateDayLinePos--) { // 倒查，
			pStock = gl_pDataContainerChinaStock->GetStock(lCurrentUpdateDayLinePos);
			if (!pStock->IsUpdateDayLine()) { // 需要更新？
				continue;
			}
			if (pStock->GetDayLineEndDate() >= gl_pChinaMarket->GetLastTradeDate()) {//上一交易日的日线数据已经存储？此时已经处理过一次日线数据了，无需再次处理。
				pStock->SetUpdateDayLine(false);
				continue;
			}
			fFound = true;
			break;
		}
		if (fFound) {
			const auto product = make_shared<CProductEastmoneyDayLine>();
			product->SetIndex(lCurrentUpdateDayLinePos);
			product->SetInquiringSymbol(pStock->GetSymbol());
			StoreInquiry(product);
			SetDownLoadingStockCode(pStock->GetSymbol());
			gl_systemMessage.SetStockCodeForInquiryDayLine(pStock->GetSymbol());
			return true;
		}
		else {
			SetUpdateDayLine(false);
			const string str = "中国市场股票日线历史数据更新完毕";
			gl_systemMessage.PushInformationMessage(str);
		}
	}
	return false;
}

void CEastmoneyDayLineDataSource::CheckWebData(const string& text) {
	ABSL_DCHECK(m_pCurrentProduct != nullptr);

	m_eErrorMessageData = ERROR_NO_ERROR_;
	// 第一次switch处理非json数据格式的错误
	switch (m_lHTTPStatusCode) {
	case 501://请求功能尚未实现，实际是服务器正处于维护状态
		m_PrevInquireTimePoint += seconds(1800); // 半小时后再查。
		m_InquiringTime += 1000; // 每次出现拒绝访问时都将查询间隔时间延长1秒。
		break;
	case 200:
		// everything is OK
		break;
	default: // something wrong,
		ABSL_DLOG(INFO) << "关闭东方财富日线服务\n";
		m_PrevInquireTimePoint += seconds(1800); // 半小时后再查。
		break;
	}
}

/// <summary>
/// 这里的strStockCode为标准制式：600000.SS，000001.SZ，
/// </summary>
/// <param name="strStockCode"></param>
void CEastmoneyDayLineDataSource::SetDownLoadingStockCode(const string& strStockCode) {
	m_strDownLoadingStockCode = strStockCode;
}

void CEastmoneyDayLineDataSource::IncreaseSuspendTime() noexcept {
	if (m_SuspendTime == 0) {
		m_SuspendTime = 30000;
		return;
	}
	else {
		m_SuspendTime *= 2;
	}
}

void CEastmoneyDayLineDataSource::ResetSuspendTime() noexcept {
	m_SuspendTime = 0;
}
