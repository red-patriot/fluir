#ifndef FLUIR_EDITOR_DIAGRAM_ENDPOINTS_HPP
#define FLUIR_EDITOR_DIAGRAM_ENDPOINTS_HPP

#include <QGraphicsItem>
#include <unordered_map>
#include <vector>

#include "compiler/models/id.hpp"
#include "editor/diagram/conditional.hpp"
#include "editor/diagram/function.hpp"
#include "editor/diagram/scope.hpp"
#include "editor/diagram/terminal.hpp"

namespace fluir::editor::diagram {

  /** The terminals conduits can end on. */
  class Endpoints {
   public:
    /** Adds the given terminals under the id. Terminals may be empty. Does nothing if id has already been added.
     * \return true if the terminals were added, false otherwise. */
    bool add(fluir::ID id, Terminals terminals = {});

    /** Returns the terminal at id:index where a conduit starts.
     * \return the terminal, null if nothing was found (not added or no conduit). */
    Terminal* source(fluir::ID id, int index) const;
    /** Returns the terminal at id:index where a conduit ends.
     * \return the terminal, null if nothing was found (not added or no conduit). */
    Terminal* sink(fluir::ID id, int index) const;

   private:
    std::unordered_map<fluir::ID, Terminals> terminals_;
  };

  /** Returns the ID of the element used to connect to the given terminal. */
  fluir::ID endpointIdOf(const Terminal& terminal);

  /** The terminals that are directly on the item. */
  Terminals terminalsOf(const QGraphicsItem& item);

  /** A conditional's wall-port terminals. */
  Terminals outerTerminalsOf(const Conditional& conditional);

  /** Adds the terminals of each parameter and return of the given function to endpoints.
   *
   * \return true if added successfully, false if they could not be added.
   */
  bool addSignature(Endpoints& endpoints, const Function& function);

  /** Adds the inner terminals of each port in endpoints.
   *
   * \return true if added successfully, false if they could not be added.
   */
  bool addInnerPorts(Endpoints& endpoints, const Conditional& conditional);

  /** The endpoints of the items in scope. */
  Endpoints endpointsOf(const Scope& scope);

}  // namespace fluir::editor::diagram

#endif
