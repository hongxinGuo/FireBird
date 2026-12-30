////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// 腾讯日线历史数据。
///
/// 腾讯日线服务器一次只能发送最多2000个数据，超过2000个数据的申请，需要拆分成多次方可。故而申请信息的处理只能放在DataSource中处理，
/// product中存储的是处理后的完整申请字符串。
/// 腾讯日线的申请格式为：https://web.ifzq.gtimg.cn/appstock/app/fqkline/get?param=sz000003,day,2002-12-01,2009-01-23,2000,,
///
/// 
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#include "pch.h"

#include "ChinaStockCodeConverter.h"
#include "TengxunDayLineDataSource.h"
#include "VirtualWebProduct.h"
#include "SystemMessage.h"
#include "ProductTengxunDayLine.h"

#include "ChinaMarket.h"
#include "ContainerChinaStock.h"
#include "EastmoneyDayLineDataSource.h"
#include "SystemConfiguration.h"
#include "TimeConvert.h"
#include "ChinaStock.h"

#include <random>
using std::uniform_int_distribution;
using std::make_shared;
using std::literals::chrono_literals::operator ""h;
using std::literals::chrono_literals::operator ""min;

CTengxunDayLineDataSource::CTengxunDayLineDataSource() {
	ABSL_DCHECK(gl_systemConfiguration.IsInitialized());
	m_fEnable = gl_systemConfiguration.IsUsingTengxunDayLineServer();
	//m_strHeaders = "Referer:https://gu.qq.com/\r\n\r\n";
	m_strInquiryFunction = "https://web.ifzq.gtimg.cn/appstock/app/fqkline/get?param=";
	m_iMaxNormalInquireTime = 500;

	CTengxunDayLineDataSource::Reset();
}

bool CTengxunDayLineDataSource::Reset() {
	m_fUpdateDayLine = true;
	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// 抓取日线数据.开始于09:30:00
///
///
/// 腾讯日线数据每次最多提供2000个。当所需数据超过两千个时，需要分次提取。
///
/// Note:采用随机方式申请数据，防止被腾讯日线服务器拒绝服务。目前每次申请间隔为2.5秒，随机增加1-4秒。若出现拒绝服务，则延长申请间隔为10-20秒。
///
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
bool CTengxunDayLineDataSource::GenerateInquiryMessage(const local_seconds& currentTime) {
	static int s_iSleep = 0;
	const auto llTickCount = GetTickCount();

	std::random_device r;
	// Choose a random mean between 1 and 6
	std::default_random_engine e1(r());
	uniform_int_distribution<int> uniform_dist(1000, 4000);
	int mean = uniform_dist(e1);
	uniform_int_distribution<int> uniform_dist2(10000, 20000);
	int mean2 = uniform_dist2(e1);
	if (GetHTTPStatusCode() == 501) {
		if (llTickCount < m_PrevInquireTimePoint + milliseconds(mean2 + mean)) return false; // 如果腾讯日线服务器拒绝服务，则延长申请间隔时间，一分钟后再申请。
	}
	else {
		if (llTickCount < m_PrevInquireTimePoint + milliseconds(2500 + mean)) return false;
	}

	// 先判断下次申请时间。出现网络错误时无视之，继续下次申请。
	if (!IsInquiring()) {
		m_PrevInquireTimePoint = llTickCount; // 只有当上一次申请结束后方调整计时基点，这样如果上一次申请超时结束后，保证尽快进行下一次申请。
	}

	if (gl_pChinaMarket->IsSystemReady() && IsUpdateDayLine()) {
		if (gl_pChinaMarket->IsWorkingDay() && gl_pChinaMarket->GetMarketTimeHMS().to_duration() < K_CHINA_MARKET_DAYLINE_INQUIRE_TIME_) return false;
		if (!IsInquiring()) {
			GenerateInquireDayLine();
			s_iSleep++;
			return true;
		}
	}
	return false;
}

bool CTengxunDayLineDataSource::GenerateInquireDayLine() {
	const int lStockSetSize = gl_pDataContainerChinaStock->Size();

	if (!IsInquiring() && IsUpdateDayLine()) {
		CChinaStockPtr pStock;
		bool fFound = false;
		if (gl_systemConfiguration.InquireChinaStockDayLineFirstUsingTengxunServer()) {
			for (int lCurrentUpdateDayLinePos = 0; lCurrentUpdateDayLinePos < lStockSetSize; lCurrentUpdateDayLinePos++) {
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
		}
		else {
			for (int lCurrentUpdateDayLinePos = lStockSetSize - 1; lCurrentUpdateDayLinePos >= 0; lCurrentUpdateDayLinePos--) {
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
		}
		if (fFound) {
			const auto product = make_shared<CProductTengxunDayLine>();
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

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//
/// 腾讯日线服务器一次只能发送最多2000个数据，超过2000个数据的申请，需要拆分成多次方可。故而申请信息的处理只能放在DataSource中处理，
/// product中存储的是处理后的完整申请字符串。
/// 腾讯日线的申请格式为：https://web.ifzq.gtimg.cn/appstock/app/fqkline/get?param=sz000003,day,2002-12-01,2009-01-23,2000,,
//
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
vector<CVirtualWebProductPtr> CTengxunDayLineDataSource::CreateProduct(const CChinaStockPtr& pStock) const {
	//long lStartDate = 20100101; // 强迫生成多次申请（测试用）
	long lStartDate = toFormattedDate(GetPrevDay(pStock->GetDayLineEndDate())); // 腾讯日线没有提供昨收盘信息，故而多申请一天数据来更新昨收盘。
	const long lCurrentDate = toFormattedDate(gl_pChinaMarket->GetMarketDate());
	const long yearDiffer = lCurrentDate / 10000 - lStartDate / 10000;
	const auto stockIndex = gl_pDataContainerChinaStock->GetOffset(pStock);
	vector<CVirtualWebProductPtr> vProduct;
	long l = 0;
	int iCounter = 0;
	const string strStockCode = XferStandardToTengxun(pStock->GetSymbol());
	shared_ptr<CProductTengxunDayLine> product = nullptr;
	do {
		string sStartDate = ConvertDateToTimeStamp(toLocalDays(lStartDate));
		string sEndDate;
		const long year = lStartDate / 10000;
		if ((l + 7) > yearDiffer) {
			sEndDate = ConvertDateToTimeStamp(toLocalDays(lCurrentDate));
		}
		else {
			sEndDate = ConvertDateToTimeStamp(toLocalDays((year + 6) * 10000 + 1231)); // 第七年的最后一天
		}
		const string strTotalMessage = "https://web.ifzq.gtimg.cn/appstock/app/fqkline/get?param=" + strStockCode + ",day," + sStartDate + "," + sEndDate + ",2000,,";
		product = make_shared<CProductTengxunDayLine>();
		product->SetInquiringSymbol(pStock->GetSymbol());
		product->SetIndex(stockIndex);
		product->SetInquiryFunction(strTotalMessage);
		vProduct.push_back(product);
		l += 7;
		lStartDate = (year + 7) * 10000 + 101;
		iCounter++;
	} while (l <= yearDiffer);

	if (iCounter > 0) {
		for (auto& p : vProduct) {
			dynamic_pointer_cast<CProductTengxunDayLine>(p)->SetInquiryNumber(iCounter);
		}
	}
	ABSL_DCHECK(iCounter == vProduct.size());
	return vProduct;
}

/// <summary>
/// 这里的strStockCode为标准制式：600000.SS，000001.SZ，
/// </summary>
/// <param name="strStockCode"></param>
void CTengxunDayLineDataSource::SetDownLoadingStockCode(const string& strStockCode) {
	m_strDownLoadingStockCode = strStockCode;
}
