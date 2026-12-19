#include "pch.h"

#include <benchmark/benchmark.h>

#include "dataBaseConnector.h"
#include "Initialization.h"

//BENCHMARK_MAIN();

void GlobalSetup() {
	InitSqlppMySQLConnectionPool("Test", "test", "stock_market_test");
	InitializeMarkets();
}

int main(int argc, char** argv) {
	benchmark::Initialize(&argc, argv);
	if (benchmark::ReportUnrecognizedArguments(argc, argv)) return 1;

	GlobalSetup();

	benchmark::RunSpecifiedBenchmarks();
	benchmark::Shutdown();

	return 0;
}
