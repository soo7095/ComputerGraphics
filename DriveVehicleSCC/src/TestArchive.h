#pragma once
#include "Simulation.h"
#include <filesystem>
namespace scc {
namespace fs=std::filesystem;
struct ArchiveRun {std::string name,reason,created;Config config;std::vector<Sample> data;};
struct RunSummary {double duration=0,minGap=0,gapRmse=0,minTTC=0,axRmse=0,jerkRms=0,maxJerk=0,minAx=0;bool collision=false;};
struct ArchiveInfo {std::string name,reason,created;Config config;RunSummary summary;size_t samples=0;int formatVersion=1;};
ArchiveInfo loadRunInfo(const fs::path&);
std::string encodeCase(const Config&);
void saveCase(const fs::path&,const Config&);Config loadCase(const fs::path&);
void saveRun(const fs::path&,const ArchiveRun&);ArchiveRun loadRun(const fs::path&);
RunSummary summarize(const ArchiveRun&);
std::vector<double> sweepValues(double first,double last,double step);
void exportReportFiles(const fs::path&,const std::vector<fs::path>&);
void exportReport(const fs::path&,const std::vector<ArchiveRun>&);
}
