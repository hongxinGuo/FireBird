///////////////////////////////////////////////////////////////////////////////////////////
//
// 所有使用Mock类测试ChinaMarket的函数皆位于此文件中。
//
///////////////////////////////////////////////////////////////////////////////////////////
#include "pch.h"

#include "GeneralCheck.h"

#include "ContainerTiingoStock.h"
#include "TiingoStock.h"

#include "MockWorldMarket.h"

#include "FinnhubDataSource.h"
#include "SinaRTDataSource.h"
#include "SystemConfiguration.h"
#include "SystemMessage.h"
#include "TimeConvert.h"

using namespace testing;
using std::make_shared;

namespace {
	CMockWorldMarketPtr s_pMockWorldMarket;
}

namespace FireBirdTest {
	class CMockWorldMarketTest : public Test {
	protected:
		static void SetUpTestSuite() {
			SCOPED_TRACE("");
			GeneralCheck();

			//EXPECT_EQ(gl_pDataContainerChinaStock->GetDayLineNeedUpdateNumber(), gl_pDataContainerChinaStock->Size());
			EXPECT_EQ(gl_systemMessage.InformationSize(), 0) << gl_systemMessage.PopInformationMessage();

			s_pMockWorldMarket = make_shared<CMockWorldMarket>(); // 在此生成，
			s_pMockWorldMarket->ResetMarket();
			EXPECT_FALSE(s_pMockWorldMarket->IsSystemReady()) << "市场默认为尚未准备好";
			s_pMockWorldMarket->SetSystemReady(true);// 测试系统默认为准备好了

			EXPECT_EQ(gl_systemMessage.InformationSize(), 2) << gl_systemMessage.PopInformationMessage();
			auto s = gl_systemMessage.PopInformationMessage();
			auto s3 = gl_systemMessage.PopInformationMessage();
			gl_systemMessage.PopInnerSystemInformationMessage();

			while (!s_pMockWorldMarket->IsMarketTaskEmpty()) s_pMockWorldMarket->DiscardCurrentMarketTask();

			for (int i = 0; i < gl_pDataContainerTiingoStock->Size(); i++) {
				auto pStock = gl_pDataContainerTiingoStock->GetStock(i);
				pStock->SetUpdateProfileDB(false);
				pStock->SetUpdateDayLine(true);
				pStock->SetUpdateDayLineDB(false);
			}
			EXPECT_FALSE(gl_pDataContainerTiingoStock->IsUpdateProfileDB());
		}

		static void TearDownTestSuite() {
			s_pMockWorldMarket = nullptr;

			SCOPED_TRACE("");
			GeneralCheck();
		}

		void SetUp() override {
			//EXPECT_EQ(gl_pDataContainerChinaStock->GetDayLineNeedUpdateNumber(), gl_pDataContainerChinaStock->Size());
			SCOPED_TRACE("");
			GeneralCheck();
			gl_systemConfiguration.SetExitingSystem(false);
			gl_pFinnhubDataSource->SetUpdateStockProfile(true);
			EXPECT_EQ(gl_pFinnhubDataSource->InquiryQueueSize(), 0);
			EXPECT_TRUE(s_pMockWorldMarket->IsMarketTaskEmpty());
		}

		void TearDown() override {
			// clearUp
			EXPECT_EQ(gl_pFinnhubDataSource->InquiryQueueSize(), 0);

			EXPECT_TRUE(s_pMockWorldMarket->IsSystemReady());
			EXPECT_TRUE(s_pMockWorldMarket->IsMarketTaskEmpty());

			EXPECT_FALSE(gl_pDataContainerTiingoStock->IsUpdateProfileDB());

			SCOPED_TRACE("");
			GeneralCheck();
		}
	};

	TEST_F(CMockWorldMarketTest, TestIsResetTime) {
		EXPECT_FALSE(gl_pDataContainerTiingoStock->IsUpdateProfileDB());
		EXPECT_CALL(*s_pMockWorldMarket, GetResetTime())
		.WillRepeatedly(Return(local_seconds{ 1h + 30min + 0s }));

		s_pMockWorldMarket->TEST_SetMarketTime(local_seconds(1h + 20min + 0s));
		EXPECT_FALSE(s_pMockWorldMarket->IsResetTime());
		s_pMockWorldMarket->TEST_SetMarketTime(local_seconds(1h + 20min + 1s));

		EXPECT_TRUE(s_pMockWorldMarket->IsResetTime());
		s_pMockWorldMarket->TEST_SetMarketTime(local_seconds(1h + 34min + 59s));
		EXPECT_TRUE(s_pMockWorldMarket->IsResetTime());
		s_pMockWorldMarket->TEST_SetMarketTime(local_seconds(1h + 35min + 0s));
		EXPECT_FALSE(s_pMockWorldMarket->IsResetTime());
		EXPECT_FALSE(gl_pDataContainerTiingoStock->IsUpdateProfileDB());
	}

	TEST_F(CMockWorldMarketTest, TestIsReadyToInquireWebData1) {
		EXPECT_EQ(gl_systemConfiguration.GetChinaMarketRealtimeServer(), 0) << "默认新浪实时数据服务器";
		EXPECT_CALL(*s_pMockWorldMarket, GetResetTime())
		.WillRepeatedly(Return(local_seconds(1h + 30min + 0s)));

		s_pMockWorldMarket->TEST_SetMarketTime(local_seconds(1h + 20min + 0s));
		EXPECT_TRUE(s_pMockWorldMarket->IsReadyToInquireWebData());
		s_pMockWorldMarket->TEST_SetMarketTime(local_seconds(1h + 20min + 1s));
		EXPECT_FALSE(s_pMockWorldMarket->IsReadyToInquireWebData());
		s_pMockWorldMarket->TEST_SetMarketTime(local_seconds(1h + 34min + 59s));
		EXPECT_FALSE(s_pMockWorldMarket->IsReadyToInquireWebData());
		s_pMockWorldMarket->TEST_SetMarketTime(local_seconds(1h + 35min + 0s));
		EXPECT_TRUE(s_pMockWorldMarket->IsReadyToInquireWebData());
	}
}
