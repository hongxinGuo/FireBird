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
	m_iMaxNormalInquireTime = 500;
	m_iSuspendTimeDeration = 10 * 60 * 1000; // 10分钟
	m_SuspendTime = 0;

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
	std::uniform_int_distribution<int> uniform_dist(1000, 6000);
	int mean = uniform_dist(e1);
	if (s_iSleep > 10 + s_number) {
		s_iSleep = 0;
		s_number = mean / 500;
		int time = 90000 + mean;
		m_PrevInquireTimePoint += milliseconds(time);
	}

	const auto llTickCount = GetTickCount();
	if (llTickCount < m_PrevInquireTimePoint + milliseconds(m_SuspendTime + m_InquiringTime + mean)) return false;
	// 先判断下次申请时间。出现网络错误时无视之，继续下次申请。
	if (!IsInquiring()) {
		m_PrevInquireTimePoint = llTickCount; // 只有当上一次申请结束后方调整计时基点，这样如果上一次申请超时结束后，保证尽快进行下一次申请。
	}

	if (gl_pChinaMarket->IsSystemReady() && gl_pDataContainerChinaStock->IsUpdateDayLine()) {
		if (gl_pChinaMarket->IsWorkingDay() && gl_pChinaMarket->GetMarketTimeHMS().to_duration() < K_CHINA_MARKET_DAYLINE_INQUIRE_TIME_ + 30min) return false;// EaseMoney日线服务器做为辅助服务器，申请晚于Tengxun日线服务器半小时。
		if (!IsInquiring()) {
			s_iSleep++;
			GenerateDayLine();
			return true;
		}
	}
	return false;
}

bool CEastmoneyDayLineDataSource::GenerateDayLine() {
	const int lStockSetSize = gl_pDataContainerChinaStock->Size();
	if (!IsInquiring() && IsUpdateDayLine()) {
		int currentUpdateDayLinePos;
		CChinaStockPtr pStock;
		bool fFound = false;
		if (gl_systemConfiguration.InquireChinaStockDayLineFirstUsingTengxunServer()) {
			for (currentUpdateDayLinePos = lStockSetSize - 1; currentUpdateDayLinePos >= 0; currentUpdateDayLinePos--) { // 倒查，
				pStock = gl_pDataContainerChinaStock->GetStock(currentUpdateDayLinePos);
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
		}
		else {
			for (currentUpdateDayLinePos = 0; currentUpdateDayLinePos < lStockSetSize; currentUpdateDayLinePos++) { // 正查，
				pStock = gl_pDataContainerChinaStock->GetStock(currentUpdateDayLinePos);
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
		}
		if (fFound) {
			const auto product = make_shared<CProductEastmoneyDayLine>();
			product->SetIndex(currentUpdateDayLinePos);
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

/// <summary>
/// 这里的strStockCode为标准制式：600000.SS，000001.SZ，
/// </summary>
/// <param name="strStockCode"></param>
void CEastmoneyDayLineDataSource::SetDownLoadingStockCode(const string& strStockCode) {
	m_strDownLoadingStockCode = strStockCode;
}
