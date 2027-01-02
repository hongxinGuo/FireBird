#include "pch.h"

#include <gtest/gtest.h>

#include "GeneralCheck.h"
#include "ChinaMarket.h"
#include "DayLine.h"
#include "ProductTengxunDayLine.h"
#include "TimeConvert.h"

using namespace testing;
using std::make_shared;

namespace FireBirdTest {
	class CProductTengxunDayLineTest : public Test {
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
			tengxunDayLine.SetInquiryNumber(1);
		}

		void TearDown() override {
			// clearUp
			SCOPED_TRACE("");
			GeneralCheck();
		}

	protected:
		CProductTengxunDayLine tengxunDayLine;
	};

	TEST_F(CProductTengxunDayLineTest, TestInitialize) {
		EXPECT_EQ(tengxunDayLine.GetInquiryFunction(), "https://web.ifzq.gtimg.cn/appstock/app/fqkline/get");
	}

	TEST_F(CProductTengxunDayLineTest, TestSetInquiryNumber) {
		tengxunDayLine.SetInquiryNumber(5);

		EXPECT_EQ(tengxunDayLine.GetInquiryNumber(), 5);
	}

	TEST_F(CProductTengxunDayLineTest, TestCreateHeader) {
		const auto header = tengxunDayLine.CreateHeader();

		ASSERT_EQ(header.size(), 6);
		EXPECT_EQ(header.at("Referer"), "https://gu.qq.com");
		EXPECT_EQ(header.at("Accept"), "*/*");
		EXPECT_EQ(header.at("Cache-Control"), "no-cache");
		EXPECT_EQ(header.at("Accept-Encoding"), "gzip, deflate");
		EXPECT_EQ(header.at("Accept-Language"), "zh-CN,zh;q=0.9,en;q=0.8");
		EXPECT_EQ(header.at("Connection"), "keep_alive");
	}

	TEST_F(CProductTengxunDayLineTest, TestWebStatusCheckForbidden) {
		cpr::Response response;
		response.status_code = 403;

		tengxunDayLine.WebStatusCheck(response);

		EXPECT_TRUE(tengxunDayLine.IsNoRightToAccess());
		EXPECT_EQ(tengxunDayLine.GetReceivedDataStatus(), NO_ACCESS_RIGHT_);
	}

	TEST_F(CProductTengxunDayLineTest, TestCheckAndPrepareDayLineSortsAndSetsLastClose) {
		vector<CDayLine> dayLines(3);
		dayLines[0].SetDate(20200103);
		dayLines[0].SetClose(103);
		dayLines[0].SetLastClose(903);
		dayLines[1].SetDate(20200101);
		dayLines[1].SetClose(101);
		dayLines[1].SetLastClose(901);
		dayLines[2].SetDate(20200102);
		dayLines[2].SetClose(102);
		dayLines[2].SetLastClose(902);

		tengxunDayLine.CheckAndPrepareDayLine(dayLines);

		ASSERT_EQ(dayLines.size(), 3);
		EXPECT_EQ(dayLines[0].GetDate(), toLocalDays(20200101));
		EXPECT_EQ(dayLines[0].GetLastClose(), 901);
		EXPECT_EQ(dayLines[1].GetDate(), toLocalDays(20200102));
		EXPECT_EQ(dayLines[1].GetClose(), 102);
		EXPECT_EQ(dayLines[1].GetLastClose(), 101);
		EXPECT_EQ(dayLines[2].GetDate(), toLocalDays(20200103));
		EXPECT_EQ(dayLines[2].GetClose(), 103);
		EXPECT_EQ(dayLines[2].GetLastClose(), 102);
	}

	TEST_F(CProductTengxunDayLineTest, TestCheckAndPrepareDayLineHandlesEmptyAndSingleDay) {
		vector<CDayLine> dayLines;
		tengxunDayLine.CheckAndPrepareDayLine(dayLines);
		EXPECT_TRUE(dayLines.empty());

		dayLines.emplace_back();
		dayLines.front().SetDate(20200101);
		dayLines.front().SetLastClose(900);
		tengxunDayLine.CheckAndPrepareDayLine(dayLines);

		ASSERT_EQ(dayLines.size(), 1);
		EXPECT_EQ(dayLines.front().GetDate(), toLocalDays(20200101));
		EXPECT_EQ(dayLines.front().GetLastClose(), 900);
	}
}
