#include "pch.h"

#include <gtest/gtest.h>

#include "GeneralCheck.h"

#include "ChinaMarket.h"
#include "ChinaStock.h"
#include "ContainerChinaStock.h"
#include "EastmoneyDayLineDataSource.h"
#include "ProductEastmoneyDayLine.h"
#include "DayLine.h"
#include "TimeConvert.h"

using namespace testing;

namespace FireBirdTest {
	class CProductEastDayLineTest : public Test {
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
		}

		void TearDown() override {
			// clearUp
			SCOPED_TRACE("");
			GeneralCheck();
		}

	protected:
		CProductEastmoneyDayLine eastmoneyDayLine;
	};

	TEST_F(CProductEastDayLineTest, TestInitialize) {
		EXPECT_STREQ(eastmoneyDayLine.GetInquiryFunction().c_str(), "https://push2his.eastmoney.com/api/qt/stock/kline/get");
	}

	TEST_F(CProductEastDayLineTest, TestParseEastmoneyDayLine) {
		const string sDayLine = R"({"rc":0,"rt":17,"svr": 177617942,"lt":1,"full":0,"dlmkts":"","dsc":"0",
    "data": {
        "code": "688612",
        "market": 1,
        "name": "威迈斯",
        "decimal": 2,
        "dktotal": 833,
        "preKPrice": 24.75,
        "klines": [
            "2026-12-25,24.85,24.55,24.98,24.19,13645,33460995.00,3.19,-0.81,-0.20,0.54",
            "2026-12-28,24.58,24.16,24.58,24.08,14737,35772101.00,2.04,-1.59,-0.39,0.58",
            "2026-12-29,24.22,24.16,24.36,23.63,16939,40566668.00,3.02,0.00,0.00,0.66",
            "2026-12-30,23.95,23.48,24.00,23.34,19534,46185024.00,2.73,-2.81,-0.68,0.77"
        ]
			}
		})";
		const string sEastmoneyDayLine = R"({"rc":0,"rt":17,"svr":183641822,"lt":1,"full":0,"dlmkts":"","dsc":"0","data":{"code":"601872","market":1,"name":"招商轮船","decimal":2,"dktotal":4621,"preKPrice":6.08,"klines":["2024-12-18,6.11,6.18,6.28,6.10,842743,542829495.00,2.96,1.64,0.10,1.03","2024-12-19,6.15,6.09,6.16,6.03,528781,333859220.00,2.10,-1.46,-0.09,0.65","2024-12-20,6.08,5.97,6.10,5.97,701931,437784952.00,2.13,-1.97,-0.12,0.86","2024-12-23,5.95,6.06,6.08,5.95,675187,423018527.00,2.18,1.51,0.09,0.83","2024-12-24,6.04,6.30,6.34,6.03,1129216,727525144.00,5.12,3.96,0.24,1.39","2024-12-25,6.30,6.26,6.36,6.24,456611,296825401.00,1.90,-0.63,-0.04,0.56","2024-12-26,6.26,6.19,6.26,6.15,374180,239964964.00,1.76,-1.12,-0.07,0.46","2024-12-27,6.16,6.24,6.25,6.16,371161,239139229.00,1.45,0.81,0.05,0.46","2024-12-30,6.24,6.29,6.31,6.23,377719,245904544.00,1.28,0.80,0.05,0.46","2024-12-31,6.29,6.18,6.32,6.17,483794,313479921.00,2.38,-1.75,-0.11,0.59"]}})";

		const shared_ptr<vector<CDayLine>> pvDayLine = eastmoneyDayLine.Parse(sEastmoneyDayLine, "601872.SS");

		EXPECT_EQ(pvDayLine->size(), 10);
		EXPECT_EQ(pvDayLine->at(0).GetStockSymbol(), "601872.SS") << "此时使用标准股票代码形式";
		EXPECT_EQ(pvDayLine->at(0).GetDate(), toLocalDays(20241218));
		EXPECT_EQ(pvDayLine->at(0).GetOpen(), 6110);
		EXPECT_EQ(pvDayLine->at(0).GetClose(), 6180);
		EXPECT_EQ(pvDayLine->at(0).GetHigh(), 6280);
		EXPECT_EQ(pvDayLine->at(0).GetLow(), 6100);
		EXPECT_EQ(pvDayLine->at(0).GetLastClose(), 0) << "第一个数据没有昨收盘数据";
		EXPECT_EQ(pvDayLine->at(0).GetVolume(), 84274300);
		EXPECT_EQ(pvDayLine->at(1).GetStockSymbol(), "601872.SS") << "此时使用标准股票代码形式";
		EXPECT_EQ(pvDayLine->at(1).GetDate(), toLocalDays(20241219));
		EXPECT_EQ(pvDayLine->at(1).GetOpen(), 6150);
		EXPECT_EQ(pvDayLine->at(1).GetClose(), 6090);
		EXPECT_EQ(pvDayLine->at(1).GetHigh(), 6160);
		EXPECT_EQ(pvDayLine->at(1).GetLow(), 6030);
		EXPECT_EQ(pvDayLine->at(1).GetLastClose(), 6180) << "第二个数据使用前一天的收盘数据";
		EXPECT_EQ(pvDayLine->at(1).GetVolume(), 52878100);
	}

	TEST_F(CProductEastDayLineTest, TestParseEastmoneyDayLine2) {
		const string sDayLine = R"({"rc":0,"rt":17,"svr": 177617942,"lt":1,"full":0,"dlmkts":"","dsc":"0",
    "data": {
        "code": "688612",
        "market": 1,
        "name": "威迈斯",
        "decimal": 2,
        "dktotal": 833,
        "preKPrice": 24.75,
        "klines": [
            "2026-12-25,24.85,24.55,24.98,24.19,13645,33460995.00,3.19,-0.81,-0.20,0.54",
            "2026-12-28,24.58,24.16,24.58,24.08,14737,35772101.00,2.04,-1.59,-0.39,0.58",
            "2026-12-29,24.22,24.16,24.36,23.63,16939,40566668.00,3.02,0.00,0.00,0.66",
            "2026-12-30,23.95,23.48,24.00,23.34,19534,46185024.00,2.73,-2.81,-0.68,0.77"
        ]
    }
})";

		const shared_ptr<vector<CDayLine>> pvDayLine = eastmoneyDayLine.Parse(sDayLine, "688612.SS");

		EXPECT_EQ(pvDayLine->size(), 4);
		EXPECT_EQ(pvDayLine->at(0).GetStockSymbol(), "688612.SS") << "此时使用标准股票代码形式";
		EXPECT_EQ(pvDayLine->at(0).GetDate(), toLocalDays(20261225));
		EXPECT_EQ(pvDayLine->at(0).GetOpen(), 24850);
		EXPECT_EQ(pvDayLine->at(0).GetClose(), 24550);
		EXPECT_EQ(pvDayLine->at(0).GetHigh(), 24980);
		EXPECT_EQ(pvDayLine->at(0).GetLow(), 24190);
		EXPECT_EQ(pvDayLine->at(0).GetLastClose(), 0) << "第一个数据没有昨收盘数据";
		EXPECT_EQ(pvDayLine->at(0).GetVolume(), 1364500);
		EXPECT_EQ(pvDayLine->at(1).GetStockSymbol(), "688612.SS") << "此时使用标准股票代码形式";
		EXPECT_EQ(pvDayLine->at(1).GetDate(), toLocalDays(20261228));
		EXPECT_EQ(pvDayLine->at(1).GetOpen(), 24580);
		EXPECT_EQ(pvDayLine->at(1).GetClose(), 24160);
		EXPECT_EQ(pvDayLine->at(1).GetHigh(), 24580);
		EXPECT_EQ(pvDayLine->at(1).GetLow(), 24080);
		EXPECT_EQ(pvDayLine->at(1).GetLastClose(), 24550) << "第二个数据使用前一天的收盘数据";
		EXPECT_EQ(pvDayLine->at(1).GetVolume(), 1473700);
		EXPECT_EQ(pvDayLine->at(2).GetDate(), toLocalDays(20261229));
		EXPECT_EQ(pvDayLine->at(2).GetLow(), 23630);
		EXPECT_EQ(pvDayLine->at(2).GetLastClose(), 24160) << "第三个数据使用前一天的收盘数据";
		EXPECT_EQ(pvDayLine->at(2).GetVolume(), 1693900);
	}

	TEST_F(CProductEastDayLineTest, TestParseEastmoneyDayLine3) {
		const string sEastmoneyDayLine = R"({"rc":100,"rt":1,"svr":181669693,"lt":1,"full":1,"dlmkts":"","dsc":"0","data":null})";

		const shared_ptr<vector<CDayLine>> pvDayLine = eastmoneyDayLine.Parse(sEastmoneyDayLine, "601872.SS");

		EXPECT_EQ(pvDayLine->size(), 0);
	}

	TEST_F(CProductEastDayLineTest, TestCreateParameters) {
		eastmoneyDayLine.SetIndex(0); // 设置股票为000001.SS

		auto parameters = eastmoneyDayLine.CreateParameters();
		cpr::CurlHolder holder;
		const string content = parameters.GetContent();
		string s = "secid=1.000001&fields1=f1,f2,f3,f4,f5,f6&fields2=f51,f52,f53,f54,f55,f56,f57,f58,f59,f60,f61&klt=101&fqt=1&end=";
		auto date = toFormattedDateString(gl_pChinaMarket->GetMarketDate());
		s += date + "&lmt=20000";
		EXPECT_STREQ(content.c_str(), s.c_str());
	}

	TEST_F(CProductEastDayLineTest, TestCreateCookie) {
		const auto cookies = eastmoneyDayLine.CreateCookie();
		EXPECT_EQ(std::ranges::distance(cookies), 3);

		map<string, string> cookieValues;
		for (const auto& cookie : cookies) {
			cookieValues.emplace(cookie.GetName(), cookie.GetValue());
		}

		EXPECT_EQ(cookieValues.at("st_asi"), "delete");
		EXPECT_EQ(cookieValues.at("st_inapp"), "0");
		const string& id = cookieValues.at("qgqp_b_id");
		ASSERT_EQ(id.size(), 32);
		EXPECT_THAT(id, MatchesRegex("[0-9a-f]{32}"));
	}

	TEST_F(CProductEastDayLineTest, TestCreateHeader) {
		const auto header = eastmoneyDayLine.CreateHeader();

		EXPECT_EQ(header.at("Host"), "push2his.eastmoney.com");
		EXPECT_EQ(header.at("Referer"), "https://quote.eastmoney.com");
		EXPECT_THAT(header.at("User-Agent"), StartsWith("Mozilla/5.0 ("));
		EXPECT_EQ(header.at("Sec-Fetch-Mode"), "cors");
		EXPECT_EQ(header.at("Accept"), "*/*");
	}

	TEST_F(CProductEastDayLineTest, TestUpdateSystemStatusOnSuccess) {
		const auto stock = gl_pDataContainerChinaStock->GetStock(0);
		const bool wasUpdateDayLine = stock->IsUpdateDayLine();
		const int wasSuspendTime = gl_pEastmoneyDayLineDataSource->GetSuspendTime();
		const auto wasHTTPStatusCode = gl_pEastmoneyDayLineDataSource->GetHTTPStatusCode();

		stock->SetUpdateDayLine(true);
		eastmoneyDayLine.SetIndex(0);
		eastmoneyDayLine.SetStatusCode(200);
		eastmoneyDayLine.SetErrorCode(cpr::ErrorCode::OK);
		gl_pEastmoneyDayLineDataSource->SuspendTime();

		eastmoneyDayLine.UpdateSystemStatus();

		EXPECT_FALSE(stock->IsUpdateDayLine());
		EXPECT_EQ(gl_pEastmoneyDayLineDataSource->GetSuspendTime(), 0);

		stock->SetUpdateDayLine(wasUpdateDayLine);
		gl_pEastmoneyDayLineDataSource->ResetSuspendTime();
		if (wasSuspendTime > 0) gl_pEastmoneyDayLineDataSource->SuspendTime();
		gl_pEastmoneyDayLineDataSource->SetHTTPStatusCode(wasHTTPStatusCode);
	}

	TEST_F(CProductEastDayLineTest, TestUpdateSystemStatusOnWebError) {
		const int wasSuspendTime = gl_pEastmoneyDayLineDataSource->GetSuspendTime();
		const auto wasHTTPStatusCode = gl_pEastmoneyDayLineDataSource->GetHTTPStatusCode();

		gl_pEastmoneyDayLineDataSource->ResetSuspendTime();
		eastmoneyDayLine.SetStatusCode(503);
		eastmoneyDayLine.SetErrorCode(cpr::ErrorCode::OK);

		eastmoneyDayLine.UpdateSystemStatus();

		EXPECT_EQ(gl_pEastmoneyDayLineDataSource->GetHTTPStatusCode(), 503);
		EXPECT_EQ(gl_pEastmoneyDayLineDataSource->GetSuspendTime(), 10 * 60 * 1000);

		gl_pEastmoneyDayLineDataSource->ResetSuspendTime();
		if (wasSuspendTime > 0) gl_pEastmoneyDayLineDataSource->SuspendTime();
		gl_pEastmoneyDayLineDataSource->SetHTTPStatusCode(wasHTTPStatusCode);
	}

}
