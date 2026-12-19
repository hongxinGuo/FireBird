///////////////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// Tiingo.com的支持股票代码查询类。Tiingo.com提供的股票代码查询接口，返回所有支持的股票代码。此类用于获取Tiingo支持的股票代码，并将其存储在数据库中。
///
/// Note: 目前只存储以下exchange的代码：NYSE,NASDAQ,NYSE ARCA,NYSE MKT, BATS
///
///
///
///
///
///
////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#include "pch.h"

#include "TiingoStock.h"
#include "ProductTiingoSupportedTickers.h"

#include "TiingoDataSource.h"

#include "simdjsonGetValue.h"
#include "TimeConvert.h"
#include "WorldMarket.h"

#include <sqlpp23/sqlpp23.h>

#include "AlpacaDataSource.h"
#include "ContainerTiingoStock.h"
#include "ContainerTiingoSymbol.h"
#include "StockMarketSQLTable.h"

#include "dataBaseConnector.h"
#include "log.h"
#include "SystemMessage.h"
#include "cpr/cpr.h"

#include "zip.h"

using std::chrono::local_time;
using std::istringstream;
using std::make_shared;
using std::chrono::local_days;
using std::chrono::parse;
using std::literals::chrono_literals::operator ""d;

using namespace simdjson;

static std::set<string> setValidExchange{
	"NYSE", "NASDAQ"
};

CProductTiingoSupportedTickers::CProductTiingoSupportedTickers() {
	m_strInquiryFunction = "https://apimedia.tiingo.com/docs/tiingo/daily/supported_tickers.zip"; // supported_tickers.zip压缩文件的网址
}

// 辅助：去除 CSV 单元格两侧的双引号
std::string unquote(const std::string& str) {
	if (str.size() >= 2 && str.front() == '"' && str.back() == '"') {
		return str.substr(1, str.size() - 2);
	}
	return str;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// 从内存中的 ZIP 字节流解析 CSV 数据
///
/// 日期需要是有效的日期格式，且股票代码长度不超过12个字符，首字符必须为字母或数字。
///
///
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
std::vector<TickerRecord> CProductTiingoSupportedTickers::ParseZipFromMemory(const std::string& zip_data) {
	std::vector<TickerRecord> records;
	records.reserve(150000); // Tiingo 支持的股票代码数量大约在 10 万左右，预留空间以减少内存重新分配次数

	zip_error_t zerr;
	zip_error_init(&zerr);

	// 1. 基于内存中的原始字节创建 zip_source (无磁盘 I/O 开销)
	zip_source_t* src = zip_source_buffer_create(zip_data.data(), zip_data.size(), 0, &zerr);
	if (!src) {
		ABSL_LOG(INFO) << "创建 memory source 失败: " << zip_error_strerror(&zerr);
		zip_error_fini(&zerr);
		return records;
	}

	// 2. 从 zip_source 打开 ZIP 结构 (zip_close 会自动清理 src)
	zip* z = zip_open_from_source(src, ZIP_RDONLY, &zerr);
	if (!z) {
		ABSL_LOG(INFO) << "打开内存 ZIP 失败: " << zip_error_strerror(&zerr);
		zip_source_free(src);
		zip_error_fini(&zerr);
		return records;
	}

	// 3. 打开 ZIP 包内第一个文件句柄 (Tiingo 支持文件默认只有一个 CSV)
	zip_file* zf = zip_fopen_index(z, 0, 0);
	if (!zf) {
		ABSL_LOG(INFO) << "读取包内 CSV 文件句柄失败";
		zip_close(z);
		return records;
	}

	// 4. 流式 Buffer 逐块读取并解析 CSV 文本
	constexpr size_t BUFFER_SIZE = 65536 * 1024; // 64MB 缓冲区
	std::vector<char> buffer(BUFFER_SIZE);
	std::string line_remainder;
	zip_int64_t bytes_read = 0;
	bool is_header = true;

	while ((bytes_read = zip_fread(zf, buffer.data(), BUFFER_SIZE)) > 0) {
		std::stringstream ss(line_remainder + std::string(buffer.data(), bytes_read));
		std::string line;

		while (std::getline(ss, line)) {
			// 若读至当前 chunk 末尾且 buffer 塞满，保留可能未截断完整的最后一行
			if (ss.eof() && bytes_read == BUFFER_SIZE) {
				line_remainder = line;
				break;
			}
			line_remainder.clear();

			// 跳过表头 (ticker,name,exchange,assetType,priceCurrency,startDate,endDate)
			if (is_header) {
				is_header = false;
				continue;
			}

			// CSV 单元格拆分
			std::stringstream line_ss(line);
			std::string cell;
			std::vector<std::string> row;
			while (std::getline(line_ss, cell, ',')) {
				row.push_back(unquote(cell));
			}

			if (row.size() < 6) continue;
			if (!setValidExchange.contains(row[1])) continue; // 只处理指定的交易所代码
			if (row[0].empty()) continue; // 跳过空的股票代码
			if (row[0].length() > 12) continue; // 有效代码不超过12个字符
			if (!std::isalnum(row[0].at(0))) continue; // 股票代码第一个字符必须为字母或者数字
			if (HaveSpace(row[0])) continue; // 股票代码不能包含空格
			if (HaveSlash(row[0])) continue; // 股票代码不能包含斜杠
			// 使用最后两列的日期作为判断是否合法的依据
			istringstream ss1(row[4]);
			local_days ld1 = std::chrono::local_days(std::chrono::days(0));
			ss1 >> parse("%F", ld1);
			istringstream ss2(row[5]);
			local_days ld2 = std::chrono::local_days(std::chrono::days(0));
			ss2 >> parse("%F", ld2);
			if (ld1 == std::chrono::local_days(std::chrono::days(0))
				|| ld2 == std::chrono::local_days(std::chrono::days(0)))
				continue; // 皆为有效日期

			records.push_back({
				row[0], // ticker
				row[1], // exchange
				row[2], // assetType
				row[3], // priceCurrency
				row[4], // startDate
				row[5]  // endDate
			});
		}
	}

	// 资源释放
	zip_fclose(zf);
	zip_close(z); // 自动解绑并释放底层 src

	return records;
}

void CProductTiingoSupportedTickers::InquireData(std::stop_token st) {
	string sToken = gl_pTiingoDataSource->GetToken();
	m_strInquiringSymbol = "All";
	m_inquiryString = m_strInquiryFunction;
	cpr::Header header{
		{ "Host", "apimedia.tiingo.com" },
		{ "Referer", "https://quote.tiingo.com" },
		{ "User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36" },
		{ "Sec-CH-UA", R"("Google Chrome";v="131", "Chromium";v="131", "Not_A Brand";v="24")" },
		{ "Sec-CH-UA-Mobile", "?0" },
		{ "Sec-CH-UA-Platform", R"("Windows")" },
		{ "Sec-Fetch-Dest", "empty" },
		{ "Sec-Fetch-Mode", "cors" },
		{ "Sec-Fetch-Site", "same-site" },
		{ "Accept", "*/*" },
		{ "Accept-Language", "zh-CN,zh;q=0.9,en;q=0.8" },
		{ "Connection", "keep_alive" }
	};
	m_r = cpr::Get(cpr::Url{ m_strInquiryFunction },
	               //CreateHeader(), Note: Tiingo supported_tickers.zip does not require token authentication, so we don't need to add the token header here.
	               header,
	               cpr::Timeout{ 60000 },       // 60s
	               cpr::ConnectTimeout{ 60000 }, // 60s
	               cpr::Redirect{ 5, true, true, cpr::PostRedirectFlags::POST_ALL },// 允许重定向
	               cpr::ProgressCallback([st](cpr::cpr_off_t downloadTotal, cpr::cpr_off_t downloadNow, cpr::cpr_off_t uploadTotal, cpr::cpr_off_t uploadNow, intptr_t userdata) {
		               gl_pTiingoDataSource->SetDownLoadNow(static_cast<int>(downloadNow));
		               return !st.stop_requested();
	               })
	);

	if (IsWebError()) {
		WebStatusCheck(m_r);
	}

	if (m_r.status_code != 200) {
		gl_systemMessage.PushErrorMessage("Tiingo stock supported_tickers.zip not found");
		return;
	}

	auto records = ParseZipFromMemory(m_r.text);

	for (const auto& record : records) {
		gl_setCurrentTiingoSupportedTickers.emplace(record.ticker); // 存储今日查询到的所有股票代码，后续用于删除数据库中不再支持的股票代码。
		if (!gl_pDataContainerTiingoStock->IsSymbol(record.ticker)) {	// 处理新的股票代码
			auto pTiingoStock = make_shared<CTiingoStock>();
			pTiingoStock->SetSymbol(record.ticker);
			pTiingoStock->SetExchange(record.exchange);
			pTiingoStock->SetAssetType(record.asset_type);
			pTiingoStock->SetUpdateProfileDB(true); // 标记为新股票，存入数据库
			pTiingoStock->SetUpdateDayLine(true); // 更新日线数据。
			pTiingoStock->SetActive(true); // 默认新股票是活跃的。保证第一次查询时会尝试下载Meta等数据
			gl_pDataContainerTiingoStock->Add(pTiingoStock);
		}
		else { // update stock profile if needed
			auto pTiingoStock = gl_pDataContainerTiingoStock->GetStock(record.ticker);
			if (pTiingoStock->GetExchange() != record.exchange) {
				pTiingoStock->SetExchange(record.exchange);
				pTiingoStock->SetUpdateProfileDB(true);
			}
			if (pTiingoStock->GetAssetType() != record.asset_type) {
				pTiingoStock->SetAssetType(record.asset_type);
				pTiingoStock->SetUpdateProfileDB(true);
			}
		}
	}

	//删除数据库中不在当日股票records中的股票及其日线数据。
	CreateDelistedStock(records);

	if (gl_pDataContainerTiingoDelistedSymbol->Size() > 0) {
		gl_pWorldMarket->SetDeleteTiingoDelistedStock(true); // 设置删除已经退市的股票标志
		gl_pWorldMarket->DeleteTiingoDelistedStock(std::stop_token{});
		gl_pWorldMarket->SetDeleteTiingoDelistedStock(false);
	}
}

void CProductTiingoSupportedTickers::CreateDelistedStock(const vector<TickerRecord>& records) {
	unordered_map<string, size_t> mapSymbol;
	mapSymbol.reserve(150000);
	size_t iCounter = 0;
	for (const auto& record : records) {
		mapSymbol[record.ticker] = mapSymbol.size();
	}

	for (size_t i = 0; i < gl_pDataContainerTiingoStock->Size(); i++) {
		auto pTiingoStock = gl_pDataContainerTiingoStock->GetStock(i);
		if (!mapSymbol.contains(pTiingoStock->GetSymbol())) {
			gl_pDataContainerTiingoDelistedSymbol->Add(pTiingoStock);
		}
	}
}

void CProductTiingoSupportedTickers::WebStatusCheck(cpr::Response& r) {
	switch (r.status_code) {
	case 0:
		ReportWebError();
		break;
	case 403: // forbidden
		m_iReceivedDataStatus = NO_ACCESS_RIGHT_;
		break;
	default:
		switch (r.status_code) {
		case 0:
			break;
		case 403: // forbidden
			m_iReceivedDataStatus = NO_ACCESS_RIGHT_;
			break;
		default:
			ReportWebError(m_strInquiringSymbol);
			break;
		}
		break;
	}
}

void CProductTiingoSupportedTickers::UpdateSystemStatus() {
	if (!IsWebError()) {
		gl_pTiingoDataSource->SetUpdateSupportedTickers(false);
		gl_systemMessage.PushInformationMessage("Tiingo supported tickers updated");
	}
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//
// 接收到的数据中有重复代码。保留活跃的；如果有多个活跃的，则保留日线更新日期最新的那个。
//
//
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////
void CProductTiingoSupportedTickers::DeleteDuplicatedSymbol(const CTiingoStocksPtr& pvTiingoStock) {
	m_containerCurrentTiingoSymbols.Reset();

	CTiingoStockPtr pStockFirst = pvTiingoStock->at(0);
	for (size_t l = 1; l < pvTiingoStock->size(); l++) {
		CTiingoStockPtr pStockNext = pvTiingoStock->at(l);
		auto s = pStockFirst->GetSymbol();
		if (s != pStockNext->GetSymbol()) { // 代码不同
			m_containerCurrentTiingoSymbols.Add(pStockFirst);
			pStockFirst = pStockNext;
		}
		else { // 相同代码
			if (pStockFirst->IsActive()) {
				if (pStockNext->IsActive()) {
					if (pStockFirst->GetDailyUpdateDate() < pStockNext->GetDailyUpdateDate()) { // 都是活跃股票时，比较最后更新日期，保留较新的那个。
						string str = "多个活跃股票:" + pStockFirst->GetSymbol();
						gl_systemMessage.PushInnerSystemInformationMessage(str);
						pStockFirst = pStockNext; // 抛弃掉前面的，否则抛弃后面的。皆不存储
					}
				}
			}
			else {
				pStockFirst = pStockNext;
			}
		}
	}
}

void CProductTiingoSupportedTickers::SaveNewSymbol() {
	try {
		using namespace StockMarket;
		const auto& t = TiingoStockNewSymbol{};
		auto db = gl_dbStockMarket.get();
		auto tx = sqlpp::start_transaction(db);
		auto multi_insert = insert_into(t).columns(t.Symbol, t.Date);

		db(sqlpp::delete_from(t));
		int nValues = 0;
		for (size_t index = 0; index < gl_pDataContainerTiingoNewSymbol->Size(); index++) {
			auto pStock = gl_pDataContainerTiingoNewSymbol->GetStock(index);
			multi_insert.add_values(
				t.Symbol = pStock->GetSymbol(),
				t.Date = toFormattedDate(gl_pWorldMarket->GetMarketDate())
			);
			++nValues;
		}
		if (nValues > 0) db(multi_insert);
		tx.commit();
	} catch (sqlpp::mysql::exception& e) {
		logErrorDatabaseException(typeid(*this).name(), "Save New Symbol", e);
	}
}

void CProductTiingoSupportedTickers::SaveDelistedSymbol() {
	try {
		using namespace StockMarket;
		const auto& t = TiingoStockDelistedSymbol{};
		auto db = gl_dbStockMarket.get();
		auto tx = sqlpp::start_transaction(db);
		auto multi_insert = insert_into(t).columns(t.Symbol, t.Date);

		db(sqlpp::delete_from(t).where(t.Date == toFormattedDate(gl_pWorldMarket->GetMarketDate())));
		int nValues = 0;
		for (size_t index = 0; index < gl_pDataContainerTiingoDelistedSymbol->Size(); index++) {
			auto pStock = gl_pDataContainerTiingoDelistedSymbol->GetStock(index);
			multi_insert.add_values(t.Symbol = pStock->GetSymbol(), t.Date = toFormattedDate(gl_pWorldMarket->GetMarketDate()));
			++nValues;
		}
		if (nValues > 0) db(multi_insert);
		tx.commit();
	} catch (sqlpp::mysql::exception& e) {
		logErrorDatabaseException(typeid(*this).name(), "Save Delisted Symbol", e);
	}
}
