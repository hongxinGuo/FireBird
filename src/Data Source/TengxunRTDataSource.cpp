#include "pch.h"

#include "TengxunRTDataSource.h"
#include "ProductTengxunRT.h"

#include "ChinaMarket.h"
#include "SystemConfiguration.h"

using namespace std;

CTengxunRTDataSource::CTengxunRTDataSource() {
	m_strInquiryFunction = "http://qt.gtimg.cn/q=";
	m_token = "";
	m_lInquiringNumber = 900; // 腾讯实时数据查询默认值

	CTengxunRTDataSource::Reset();
}

bool CTengxunRTDataSource::Reset() {
	return true;
}

bool CTengxunRTDataSource::GenerateInquiryMessage(const local_seconds& currentTime) {
	const auto llTickCount = GetTickCount();
	std::chrono::milliseconds nextTime;
	if (gl_pChinaMarket->IsSystemReady()) {
		if (currentTime > local_seconds(15h) && currentTime < local_seconds(15h + 5min)) {
			nextTime = min(gl_systemConfiguration.GetChinaMarketRTDataInquiryTime(), milliseconds(300));
		}
		else {
			nextTime = max(gl_systemConfiguration.GetChinaMarketRTDataInquiryTime(), milliseconds(10000));
		}
	}
	else {
		nextTime = min(gl_systemConfiguration.GetChinaMarketRTDataInquiryTime(), milliseconds(300));
	}

	if (llTickCount > m_PrevInquireTimePoint + nextTime) {
		// 先判断下次申请时间。出现网络错误时无视之，继续下次申请。
		if (!IsInquiring()) m_PrevInquireTimePoint = llTickCount; // 只有当上一次申请结束后方调整计时基点，这样如果上一次申请超时结束后，保证尽快进行下一次申请。
		if (!IsInquiring()) {
			const auto product = make_shared<CProductTengxunRT>();
			ABSL_DCHECK(!HaveInquiry());
			StoreInquiry(product);
			return true;
		}
	}
	return false;
}
