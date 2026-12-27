#include "pch.h"

#include <gtest/gtest.h>
#include "GeneralCheck.h"

#include "MockContainerChinaStock.h"

#include <memory>

#include "SystemMessage.h"
#include "TimeConvert.h"
#include "ChinaStock.h"
#include "SystemConfiguration.h"

using std::make_shared;

using namespace testing;

namespace {
	CMockContainerChinaStockPtr s_pMockContainerChinaStock;
}

namespace FireBirdTest {
	class CMockContainerChinaStockTest : public ::testing::Test {
	protected:
		static void SetUpTestSuite() { // 本测试类的初始化函数
			SCOPED_TRACE("");
			GeneralCheck();
			s_pMockContainerChinaStock = make_shared<CMockContainerChinaStock>();
			s_pMockContainerChinaStock->LoadProfileDB();
			while (gl_systemMessage.InformationSize() > 0) gl_systemMessage.PopInformationMessage();
		}

		static void TearDownTestSuite() {
			s_pMockContainerChinaStock = nullptr;

			SCOPED_TRACE("");
			GeneralCheck();
		}

		void SetUp() override {
			SCOPED_TRACE("");
			GeneralCheck();
		}

		void TearDown() override {
			// clearUp

			SCOPED_TRACE("");
			GeneralCheck();
		}

	protected:
	};

	TEST_F(CMockContainerChinaStockTest, TestGetActiveStockSize) {
		for (size_t l = 0; l < s_pMockContainerChinaStock->GetLoadedStockSize(); l++) {
			const auto pStock = s_pMockContainerChinaStock->GetStock(l);
			pStock->SetActive(false);
		}
		EXPECT_EQ(s_pMockContainerChinaStock->GetActiveStockSize(), 0);

		s_pMockContainerChinaStock->GetStock(0)->SetActive(true);
		s_pMockContainerChinaStock->GetStock(10)->SetActive(true);

		EXPECT_EQ(s_pMockContainerChinaStock->GetActiveStockSize(), 2);
	}

	TEST_F(CMockContainerChinaStockTest, TestSetUpdateDayLine) {
		for (size_t l = 0; l < s_pMockContainerChinaStock->GetLoadedStockSize(); l++) {
			const auto pStock = s_pMockContainerChinaStock->GetStock(l);
			pStock->SetUpdateDayLine(false);
		}

		s_pMockContainerChinaStock->SetUpdateDayLine();

		for (size_t l = 0; l < s_pMockContainerChinaStock->GetLoadedStockSize(); l++) {
			const auto pStock = s_pMockContainerChinaStock->GetStock(l);
			EXPECT_TRUE(pStock->IsUpdateDayLine());
		}
	}

	TEST_F(CMockContainerChinaStockTest, TestSetDayLineNeedMaintain) {
		for (size_t l = 0; l < s_pMockContainerChinaStock->GetLoadedStockSize(); l++) {
			const auto pStock = s_pMockContainerChinaStock->GetStock(l);
			pStock->SetUpdateDayLine(false);
			pStock->SetDayLineEndDate(toLocalDays(20200101));
		}

		s_pMockContainerChinaStock->SetDayLineNeedMaintain(K_CHINA_MARKET_DAYLINE_START_);

		for (size_t l = 0; l < s_pMockContainerChinaStock->GetLoadedStockSize(); l++) {
			const auto pStock = s_pMockContainerChinaStock->GetStock(l);
			EXPECT_TRUE(pStock->IsUpdateDayLine());
			EXPECT_TRUE(pStock->IsUpdateProfileDB());
			EXPECT_EQ(pStock->GetDayLineEndDate(), K_CHINA_MARKET_DAYLINE_START_);
		}
	}
}
