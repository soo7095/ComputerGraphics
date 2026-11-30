#pragma once
#include "Config.h"
#include <array>
namespace scc {
// The full Config remains the only simulation input. Documents contain disjoint subsets.
enum class ConfigScope { Full=0, Vehicle=1, Controller=2, Scenario=3 };
constexpr std::array<ConfigScope,3> configParts{ConfigScope::Vehicle,ConfigScope::Controller,ConfigScope::Scenario};
const char* scopeName(ConfigScope);
const char* scopeExtension(ConfigScope);
ConfigScope keyScope(const std::string& key);
Config extractConfig(const Config&, ConfigScope);
void validateConfigSchema(const Config& doc,const Config& schema,ConfigScope scope);
Config mergeConfig(const Config& draft,const Config& doc,const Config& schema,ConfigScope scope);
std::string encodeConfig(const Config& full,ConfigScope scope);
Config decodeConfig(const std::string& bytes);
// Per-document last saved/loaded snapshots; a full save never silently writes part files.
class ConfigDocuments {
 std::array<Config,4> snapshots_;
public:
 explicit ConfigDocuments(const Config& initial){rebase(initial);}
 void rebase(const Config& full);
 void record(ConfigScope scope,const Config& full);
 const Config& snapshot(ConfigScope scope)const{return snapshots_.at(static_cast<size_t>(scope));}
 bool changed(ConfigScope scope,const Config& draft)const;
 bool unsaved(ConfigScope scope,const Config& draft)const;
};
}
