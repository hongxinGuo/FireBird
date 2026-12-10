#include "pch.h"

#include <gtest/gtest.h>

#include "GeneralCheck.h"
#include "ProductTiingoPriceSnapshot.h"
#include "TimeConvert.h"

using namespace std;
using namespace testing;

namespace FireBirdTest {
	class CProductTiingoPriceSnapshotTest : public Test {
	protected:
		static void SetUpTestSuite() {
			GeneralCheck();
		}

		static void TearDownTestSuite() {
			GeneralCheck();
		}

		void SetUp() override {
			GeneralCheck();
		}

		void TearDown() override {
			GeneralCheck();
		}

	protected:
		CProductTiingoPriceSnapshot priceSnapshot;
	};

	TEST_F(CProductTiingoPriceSnapshotTest, InitializesWithExpectedInquiryFunction) {
		EXPECT_EQ(priceSnapshot.GetIndex(), 0);
		EXPECT_EQ(priceSnapshot.GetInquiringSymbol(), "");
		EXPECT_EQ(priceSnapshot.GetInquiryFunction(), "https://api.tiingo.com/tiingo/daily/prices");
	}

	TEST_F(CProductTiingoPriceSnapshotTest, ParsesDailyBars) {
		const string text = R"([
			{"ticker":"AAPL","date":"2024-01-05","close":181.18,"open":182.15,"high":183.0,"low":180.88,"volume":62379661, "divCash":1.0, "splitFactor":2.0},
			{"ticker":"MSFT","date":"2024-01-05","close":367.75,"open":368.97,"high":371.1,"low":366.5,"volume":20901504, "divCash":2.0, "splitFactor":4.0}
		])";

		const auto pRecords = priceSnapshot.Parse(text);

		ASSERT_EQ(pRecords->size(), 2);
		EXPECT_EQ(pRecords->at(0).ticker, "AAPL");
		EXPECT_EQ(pRecords->at(0).date, toLocalDays(20240105));
		EXPECT_DOUBLE_EQ(pRecords->at(0).close, 181.18);
		EXPECT_DOUBLE_EQ(pRecords->at(0).open, 182.15);
		EXPECT_DOUBLE_EQ(pRecords->at(0).high, 183.0);
		EXPECT_DOUBLE_EQ(pRecords->at(0).low, 180.88);
		EXPECT_EQ(pRecords->at(0).volume, 62379661);
		EXPECT_DOUBLE_EQ(pRecords->at(0).dividend, 1.0);
		EXPECT_DOUBLE_EQ(pRecords->at(0).splitFactor, 2.0);
		EXPECT_EQ(pRecords->at(1).ticker, "MSFT");
		EXPECT_EQ(pRecords->at(1).date, toLocalDays(20240105));
		EXPECT_DOUBLE_EQ(pRecords->at(1).close, 367.75);
		EXPECT_EQ(pRecords->at(1).volume, 20901504);
		EXPECT_DOUBLE_EQ(pRecords->at(1).dividend, 2.0);
		EXPECT_DOUBLE_EQ(pRecords->at(1).splitFactor, 4.0);
	}

	TEST_F(CProductTiingoPriceSnapshotTest, ReturnsNoRecordsForInvalidJson) {
		EXPECT_TRUE(priceSnapshot.Parse(R"({"detail":"invalid"})")->empty());
		EXPECT_TRUE(priceSnapshot.Parse(R"([{"ticker":"AAPL","date":"2024-01-05"}])")->empty());
	}
}
