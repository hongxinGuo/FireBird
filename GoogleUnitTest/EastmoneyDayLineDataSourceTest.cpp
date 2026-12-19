#include "pch.h"

#include <gtest/gtest.h>

#include "GeneralCheck.h"
#include "EastmoneyDayLineDataSource.h"
#include "ProductEastmoneyDayLine.h"

using namespace testing;
using namespace std;

namespace FireBirdTest {
	class CTestEastmoneyDayLineDataSource : public CEastmoneyDayLineDataSource {
	public:
		int GetSuspendTimeForTest() const noexcept { return m_SuspendTime; }
	};

	class CEastmoneyDayLineDataSourceTest : public Test {
	protected:
		static void SetUpTestSuite() {
			SCOPED_TRACE("");
			GeneralCheck();
		}

		static void TearDownTestSuite() {
			SCOPED_TRACE("");
			GeneralCheck();
		}

		void SetUp() override {
			SCOPED_TRACE("");
			GeneralCheck();
			EastmoneyDayLineDataSource.DiscardAllInquiry();
			EastmoneyDayLineDataSource.ResetSuspendTime();
			EastmoneyDayLineDataSource.ResetDownLoadingStockCode();
			EastmoneyDayLineDataSource.SetUpdateDayLine(true);
		}

		void TearDown() override {
			EastmoneyDayLineDataSource.DiscardAllInquiry();
			EastmoneyDayLineDataSource.ResetSuspendTime();
			EastmoneyDayLineDataSource.ResetDownLoadingStockCode();
			EastmoneyDayLineDataSource.SetUpdateDayLine(true);
			SCOPED_TRACE("");
			GeneralCheck();
		}

		CTestEastmoneyDayLineDataSource EastmoneyDayLineDataSource;
	};

	TEST_F(CEastmoneyDayLineDataSourceTest, TestInitializeAndReset) {
		EXPECT_TRUE(EastmoneyDayLineDataSource.IsUpdateDayLine());
		EXPECT_TRUE(EastmoneyDayLineDataSource.GetDownLoadingStockCode().empty());
		EXPECT_EQ(EastmoneyDayLineDataSource.GetInquiryTime(), 10000);
		EXPECT_EQ(EastmoneyDayLineDataSource.GetInquiryFunction(), "");

		EastmoneyDayLineDataSource.SetUpdateDayLine(false);
		EXPECT_TRUE(EastmoneyDayLineDataSource.Reset());
		EXPECT_TRUE(EastmoneyDayLineDataSource.IsUpdateDayLine());
	}

	TEST_F(CEastmoneyDayLineDataSourceTest, TestSetDownLoadingStockCode) {
		EastmoneyDayLineDataSource.SetDownLoadingStockCode("600000.SS");
		EXPECT_EQ(EastmoneyDayLineDataSource.GetDownLoadingStockCode(), "600000.SS");

		EastmoneyDayLineDataSource.SetDownLoadingStockCode("000001.SZ");
		EXPECT_EQ(EastmoneyDayLineDataSource.GetDownLoadingStockCode(), "000001.SZ");

		EastmoneyDayLineDataSource.ResetDownLoadingStockCode();
		EXPECT_TRUE(EastmoneyDayLineDataSource.GetDownLoadingStockCode().empty());
	}

	TEST_F(CEastmoneyDayLineDataSourceTest, TestSuspendTime) {
		EXPECT_EQ(EastmoneyDayLineDataSource.GetSuspendTimeForTest(), 0);

		EastmoneyDayLineDataSource.IncreaseSuspendTime();
		EXPECT_EQ(EastmoneyDayLineDataSource.GetSuspendTimeForTest(), 30000);

		EastmoneyDayLineDataSource.IncreaseSuspendTime();
		EXPECT_EQ(EastmoneyDayLineDataSource.GetSuspendTimeForTest(), 60000);

		EastmoneyDayLineDataSource.ResetSuspendTime();
		EXPECT_EQ(EastmoneyDayLineDataSource.GetSuspendTimeForTest(), 0);
	}

	TEST_F(CEastmoneyDayLineDataSourceTest, TestGenerateDayLineWhenUpdateDisabled) {
		EastmoneyDayLineDataSource.SetUpdateDayLine(false);

		EXPECT_FALSE(EastmoneyDayLineDataSource.GenerateDayLine());
		EXPECT_FALSE(EastmoneyDayLineDataSource.HaveInquiry());
	}

	TEST_F(CEastmoneyDayLineDataSourceTest, TestCheckWebDataStatus501) {
		EastmoneyDayLineDataSource.SetCurrentInquiry(make_shared<CProductEastmoneyDayLine>());
		EastmoneyDayLineDataSource.SetHTTPStatusCode(501);
		EastmoneyDayLineDataSource.SetInquiryTime(10000);

		EastmoneyDayLineDataSource.CheckWebData("");

		EXPECT_EQ(EastmoneyDayLineDataSource.GetInquiryTime(), 11000);
		EXPECT_EQ(EastmoneyDayLineDataSource.GetErrorMessage(), ERROR_NO_ERROR_);
	}
}
