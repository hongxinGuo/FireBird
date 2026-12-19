#include "pch.h"

#include <gtest/gtest.h>
#include "GeneralCheck.h"

#include "SystemMessage.h"

#include "TiingoDataSource.h"
#include "TiingoIEXTopOFBook.h"

#include "ProductTiingoSupportedTickers.h"
#include "TestWebData.h"
#include "WorldMarket.h"

#include <cstdint>
#include <string>

using namespace testing;
using namespace std;

namespace {
	void AppendUInt16(std::string& data, std::uint16_t value) {
		data.push_back(static_cast<char>(value & 0xff));
		data.push_back(static_cast<char>((value >> 8) & 0xff));
	}

	void AppendUInt32(std::string& data, std::uint32_t value) {
		for (int i = 0; i < 4; ++i) {
			data.push_back(static_cast<char>((value >> (i * 8)) & 0xff));
		}
	}

	std::uint32_t Crc32(const std::string& data) {
		std::uint32_t crc = 0xffffffff;
		for (const unsigned char byte : data) {
			crc ^= byte;
			for (int bit = 0; bit < 8; ++bit) {
				crc = (crc >> 1) ^ (0xedb88320 & (0 - (crc & 1)));
			}
		}
		return ~crc;
	}

	std::string CreateZipWithCsv(const std::string& csv) {
		const std::string name = "supported_tickers.csv";
		const std::uint32_t crc = Crc32(csv);
		const auto size = static_cast<std::uint32_t>(csv.size());
		const auto nameSize = static_cast<std::uint16_t>(name.size());

		std::string zip;
		AppendUInt32(zip, 0x04034b50);
		AppendUInt16(zip, 20);
		AppendUInt16(zip, 0);
		AppendUInt16(zip, 0);
		AppendUInt16(zip, 0);
		AppendUInt16(zip, 0);
		AppendUInt32(zip, crc);
		AppendUInt32(zip, size);
		AppendUInt32(zip, size);
		AppendUInt16(zip, nameSize);
		AppendUInt16(zip, 0);
		zip.append(name);
		zip.append(csv);

		const std::uint32_t localHeaderSize = 30 + static_cast<std::uint32_t>(name.size());
		const std::uint32_t centralOffset = localHeaderSize + size;
		AppendUInt32(zip, 0x02014b50);
		AppendUInt16(zip, 20);
		AppendUInt16(zip, 20);
		AppendUInt16(zip, 0);
		AppendUInt16(zip, 0);
		AppendUInt16(zip, 0);
		AppendUInt16(zip, 0);
		AppendUInt32(zip, crc);
		AppendUInt32(zip, size);
		AppendUInt32(zip, size);
		AppendUInt16(zip, nameSize);
		AppendUInt16(zip, 0);
		AppendUInt16(zip, 0);
		AppendUInt16(zip, 0);
		AppendUInt16(zip, 0);
		AppendUInt32(zip, 0);
		AppendUInt32(zip, 0);
		zip.append(name);

		const std::uint32_t centralSize = static_cast<std::uint32_t>(zip.size() - localHeaderSize - csv.size());
		AppendUInt32(zip, 0x06054b50);
		AppendUInt16(zip, 0);
		AppendUInt16(zip, 0);
		AppendUInt16(zip, 1);
		AppendUInt16(zip, 1);
		AppendUInt32(zip, centralSize);
		AppendUInt32(zip, centralOffset);
		AppendUInt16(zip, 0);
		return zip;
	}
}

namespace FireBirdTest {
	class CProductTiingoSupportedTickersTest : public Test {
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
		CProductTiingoSupportedTickers SupportedTickers;
	};

	TEST_F(CProductTiingoSupportedTickersTest, TestInitialize) {
		EXPECT_EQ(SupportedTickers.GetIndex(), 0);
		EXPECT_EQ(SupportedTickers.GetInquiringSymbol(), "");
		EXPECT_EQ(SupportedTickers.GetInquiryFunction(), "https://apimedia.tiingo.com/docs/tiingo/daily/supported_tickers.zip");
	}

	TEST_F(CProductTiingoSupportedTickersTest, UnquoteRemovesMatchingOuterQuotes) {
		EXPECT_EQ(unquote("\"AAPL\""), "AAPL");
		EXPECT_EQ(unquote("\"International Business Machines\""), "International Business Machines");
		EXPECT_EQ(unquote("AAPL"), "AAPL");
		EXPECT_EQ(unquote(""), "");
		EXPECT_EQ(unquote("\""), "\"");
		EXPECT_EQ(unquote("\"AAPL"), "\"AAPL");
		EXPECT_EQ(unquote("AAPL\""), "AAPL\"");
	}

	TEST_F(CProductTiingoSupportedTickersTest, ParseZipFromMemoryReadsValidTickers) {
		const std::string csv =
			"ticker,exchange,assetType,priceCurrency,startDate,endDate\n"
			"AAPL,NASDAQ,stock,usd,1980-12-12,2026-12-19\n"
			"IBM,NYSE,stock,usd,1962-01-02,2026-12-19\n"
			"SPY,NYSE ARCA,ETF,usd,1993-01-29,2026-12-19\n"
			"BAD,NASDAQ,stock,usd,not-a-date,2026-12-19\n"
			"TOO-LONG-SYMBOL,NASDAQ,stock,usd,2020-01-01,2026-12-19\n"
			"BAD/STOCK,NASDAQ,stock,usd,2020-01-01,2026-12-19";

		const auto records = SupportedTickers.ParseZipFromMemory(CreateZipWithCsv(csv));

		ASSERT_EQ(records.size(), 2);
		EXPECT_EQ(records[0].ticker, "AAPL");
		EXPECT_EQ(records[0].exchange, "NASDAQ");
		EXPECT_EQ(records[0].asset_type, "stock");
		EXPECT_EQ(records[0].price_currency, "usd");
		EXPECT_EQ(records[0].start_date, "1980-12-12");
		EXPECT_EQ(records[0].end_date, "2026-12-19");
		EXPECT_EQ(records[1].ticker, "IBM");
	}

	TEST_F(CProductTiingoSupportedTickersTest, ParseZipFromMemoryReturnsEmptyForInvalidZip) {
		const auto records = SupportedTickers.ParseZipFromMemory("not a zip file");

		EXPECT_TRUE(records.empty());
	}

	TEST_F(CProductTiingoSupportedTickersTest, ParseZipFromMemoryIgnoresMalformedRows) {
		const std::string csv =
			"ticker,exchange,assetType,priceCurrency,startDate,endDate\n"
			"MISSING,COLUMNS,NASDAQ\n"
			"AAPL,NASDAQ,stock,usd,1980-12-12,2026-12-19";

		const auto records = SupportedTickers.ParseZipFromMemory(CreateZipWithCsv(csv));

		ASSERT_EQ(records.size(), 1);
		EXPECT_EQ(records[0].ticker, "AAPL");
	}
}