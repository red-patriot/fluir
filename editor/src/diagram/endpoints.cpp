#include "editor/diagram/endpoints.hpp"

#include <cstddef>
#include <utility>

#include "editor/diagram/node.hpp"
#include "editor/diagram/parameter.hpp"
#include "editor/diagram/port.hpp"
#include "editor/diagram/return.hpp"

namespace fluir::editor::diagram {
  namespace {

    void collect(Terminals& into, Terminal* terminal) {
      auto& terminals = terminal->isOutput() ? into.outputs : into.inputs;
      const auto index = static_cast<std::size_t>(terminal->index());
      if (terminals.size() <= index) {
        terminals.resize(index + 1, nullptr);
      }
      terminals.at(index) = terminal;
    }

    /** Returns the terminal at index, or null if index is out of range. */
    Terminal* at(const std::vector<Terminal*>& terminals, int index) {
      const auto i = static_cast<std::size_t>(index);  // a negative index wraps past the size
      return i < terminals.size() ? terminals[i] : nullptr;
    }

  }  // namespace

  bool Endpoints::add(fluir::ID id, Terminals terminals) {
    return terminals_.try_emplace(id, std::move(terminals)).second;
  }

  Terminal* Endpoints::source(fluir::ID id, int index) const {
    const auto it = terminals_.find(id);
    return it == terminals_.end() ? nullptr : at(it->second.outputs, index);
  }

  Terminal* Endpoints::sink(fluir::ID id, int index) const {
    const auto it = terminals_.find(id);
    return it == terminals_.end() ? nullptr : at(it->second.inputs, index);
  }

  fluir::ID endpointIdOf(const Terminal& terminal) {
    const QGraphicsItem* owner = terminal.parentItem();
    if (const auto* node = dynamic_cast<const FluirNode*>(owner)) {
      return node->id();
    }
    if (const auto* param = dynamic_cast<const Parameter*>(owner)) {
      return param->id();
    }
    if (const auto* ret = dynamic_cast<const Return*>(owner)) {
      return ret->id();
    }
    const auto& port = dynamic_cast<const Port&>(*owner);
    return &terminal == port.outer() ? dynamic_cast<const Conditional&>(*port.parentItem()).id() : port.innerId();
  }

  Terminals terminalsOf(const QGraphicsItem& owner) {
    Terminals out;
    for (QGraphicsItem* child : owner.childItems()) {
      if (auto* terminal = dynamic_cast<Terminal*>(child)) {
        collect(out, terminal);
      }
    }
    return out;
  }

  Terminals outerTerminalsOf(const Conditional& conditional) {
    Terminals out;
    for (const Port* port : conditional.wallPorts()) {
      collect(out, port->outer());
    }
    return out;
  }

  bool addSignature(Endpoints& endpoints, const Function& function) {
    for (QGraphicsItem* child : function.childItems()) {
      const auto* param = dynamic_cast<Parameter*>(child);
      const auto* ret = dynamic_cast<Return*>(child);
      if ((param && !endpoints.add(param->id(), terminalsOf(*param))) ||
          (ret && !endpoints.add(ret->id(), terminalsOf(*ret)))) {
        return false;
      }
    }
    return true;
  }

  bool addInnerPorts(Endpoints& endpoints, const Conditional& conditional) {
    for (const Port* port : conditional.wallPorts()) {
      if (port->inner() == nullptr) {
        continue;
      }
      Terminals terminals;
      collect(terminals, port->inner());
      if (!endpoints.add(port->innerId(), std::move(terminals))) {
        return false;
      }
    }
    return true;
  }

  Endpoints endpointsOf(const Scope& scope) {
    Endpoints out;
    if (const auto* function = dynamic_cast<const Function*>(scope.parentItem())) {
      addSignature(out, *function);
    } else if (const auto* conditional = dynamic_cast<const Conditional*>(scope.parentItem())) {
      addInnerPorts(out, *conditional);
    }
    for (QGraphicsItem* child : scope.childItems()) {
      if (const auto* nested = dynamic_cast<const Conditional*>(child)) {
        out.add(nested->id(), outerTerminalsOf(*nested));
      } else if (const auto* node = dynamic_cast<const FluirNode*>(child)) {
        out.add(node->id(), terminalsOf(*node));
      }
    }
    return out;
  }

}  // namespace fluir::editor::diagram
