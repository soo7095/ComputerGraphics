#pragma once
#include "Controller.h"
#include <map>
#include <memory>
namespace scc {
// Portable, deterministic scalar graph. File format is independent of Qt.
struct GraphNode {int id=0; std::string type, key; double a=0,b=0,x=0,y=0; std::vector<int> inputs;};
struct ControllerGraph {std::string stage="pedal";std::vector<GraphNode> nodes;};
struct GraphBlock {const char* type;int ports;const char* description;};
const std::vector<GraphBlock>& graphBlocks();
const GraphBlock& graphBlock(const std::string&);
std::vector<std::string> graphInputs(const std::string& stage);
std::vector<std::string> graphOutputs(const std::string& stage);
bool graphKey(const std::string&);
std::string encodeGraph(const ControllerGraph&);
ControllerGraph decodeGraph(const std::string&);
ControllerGraph defaultGraph(const std::string& stage);
ControllerGraph editableUpperGraph();
struct GraphContext {double t=0,dt=.01;Observation obs; SccOutput upper;};
class GraphEngine {
 ControllerGraph graph_;std::map<int,size_t> indices_;std::vector<size_t> order_,states_;std::vector<double> values_,state_,params_;std::vector<bool> stopped_;std::map<std::string,size_t> outputs_;double resetSpeed_=0;
public:
 GraphEngine(ControllerGraph,const Config&);
 void reset(); std::map<std::string,double> step(const GraphContext&);
 const ControllerGraph& graph()const{return graph_;}
};
void validateGraphs(const Config&);
bool graphUsesParameter(const Config&,const std::string& graphKey,const std::string& parameter);
}
