#include "compiler/frontend/type_checker.hpp"

#include <algorithm>

#include <fmt/format.h>

#include "compiler/utility/results.hpp"
#include "compiler/utility/scope_guard.hpp"

namespace fluir {
  namespace {
    Results<types::TypePtr> checkType(Context& ctx, ast::Constant* constant);
    Results<types::TypePtr> checkType(Context& ctx, ast::BinaryOp* binary);
    Results<types::TypePtr> checkType(Context& ctx, ast::UnaryOp* unary);
    Results<types::TypePtr> checkType(Context& ctx, ast::Cast* cast);
    Results<types::TypePtr> checkType(Context& ctx, ast::LocalWrite* write);
    Results<types::TypePtr> checkType(Context& ctx, ast::LocalRead* read);
    Results<types::TypePtr> checkType(Context& ctx, ast::Call* call);
    Results<types::TypePtr> checkType(Context& ctx, ast::Conditional* conditional);
    Results<types::TypePtr> checkType(Context& ctx, ast::Bundle* bundle);
    Results<types::TypePtr> checkType(Context& ctx, ast::Unbundle* unbundle);

    Results<types::TypePtr> checkType(Context& ctx, ast::SubGraph& graph, std::span<const ast::ScopeInput> inputs);
    Results<types::TypePtr> checkType(Context& ctx, ast::Dependency& dependency, const FullID& dependentId);

    bool registerDeclarations(Context& ctx, const ast::AST& ast);

    void insertCast(types::TypePtr targetType, ast::Dependency& slot, ast::Node* parent) {
      slot = ast::createDependency<ast::Cast>(targetType, std::move(slot), parent->fullId(), parent->location());
      parent->setType(targetType);
    }

    Results<types::TypePtr> checkType(Context& ctx, ast::Node* node) {
      if (node->type()) {
        // This node has already been type-checked
        return node->type();
      }
      switch (node->kind()) {
        case ast::NodeKind::Constant:
          return checkType(ctx, node->as<ast::Constant>());
        case ast::NodeKind::BinaryOperator:
          return checkType(ctx, node->as<ast::BinaryOp>());
        case ast::NodeKind::UnaryOperator:
          return checkType(ctx, node->as<ast::UnaryOp>());
        case ast::NodeKind::Cast:
          return checkType(ctx, node->as<ast::Cast>());
        case ast::NodeKind::LocalWrite:
          return checkType(ctx, node->as<ast::LocalWrite>());
        case ast::NodeKind::LocalRead:
          return checkType(ctx, node->as<ast::LocalRead>());
        case ast::NodeKind::Call:
          return checkType(ctx, node->as<ast::Call>());
        case ast::NodeKind::Conditional:
          return checkType(ctx, node->as<ast::Conditional>());
        case ast::NodeKind::Bundle:
          return checkType(ctx, node->as<ast::Bundle>());
        case ast::NodeKind::Unbundle:
          return checkType(ctx, node->as<ast::Unbundle>());
      }
      diagnostic::emitInternalError("Unknown node kind encountered");
    }
  }  // namespace

  Results<ast::AST> typeCheck(Context& ctx, ast::AST graph) {
    // Pre-pass: register all function signatures before body type-checking
    // so functions can be called regardless of declaration order
    bool failed = !registerDeclarations(ctx, graph);
    for (auto& declaration : graph.declarations) {
      try {
        auto result = checkDeclType(ctx, std::move(declaration));
        if (!result.has_value()) {
          failed = true;
          continue;
        }
        declaration = std::move(result.value());
      } catch (const diagnostic::Panic&) {
        failed = true;
      }
    }
    return failed ? NoResult : std::make_optional(std::move(graph));
  }

  Results<ast::Declaration> checkDeclType(Context& ctx, ast::Declaration decl) {
    ctx.symbolTable.pushScope();
    FLUIR_SCOPE_EXIT { ctx.symbolTable.popScope(); };
    // Add all the function's parameter types as locals
    std::vector<types::TypePtr> paramTypes;
    bool paramsFailed = false;
    for (auto& param : decl.parameters) {
      try {
        auto paramType = ctx.types.findTypeNamed(param.typeName);
        if (!paramType) {
          ctx.diagnosticSink.emitAtElement(diagnostic::Code::ERROR_UNRECOGNIZED_TYPE,
                                           ctx.currentFile,
                                           FullID{decl.id, param.id},
                                           "Unrecognized type '{}' for parameter '{}'.",
                                           param.typeName,
                                           param.name);
        }
        paramTypes.push_back(paramType);
        ctx.symbolTable.addLocalVariable(param.id, paramType);
      } catch (const diagnostic::Panic&) {
        paramsFailed = true;
      }
    }
    if (paramsFailed) return NoResult;
    types::TypePtr returnType = &types::EMPTY();
    if (decl.returnValue) {
      returnType = ctx.types.findTypeNamed(decl.returnValue->typeName);
      if (!returnType) {
        ctx.diagnosticSink.emitAtElement(diagnostic::Code::ERROR_UNRECOGNIZED_TYPE,
                                         ctx.currentFile,
                                         FullID{decl.id, decl.returnValue->id},
                                         "Unrecognized return type '{}'.",
                                         decl.returnValue->typeName);
      }
    }

    auto funcType = ctx.symbolTable.getFunctionType(decl.name);
    if (!funcType) {
      funcType = ctx.symbolTable.addFunction(decl.name, {paramTypes, returnType});
    }
    decl.type = funcType;

    for (auto& node : decl.statements) {
      if (!checkType(ctx, node.get())) {
        return NoResult;
      }
    }

    // Check return is the right type, or insert a cast if necessary
    if (decl.returnValue) {
      for (auto& node : decl.statements) {
        if (node->id() != decl.returnValue->id) {
          continue;
        }
        auto* returnNode = node->as<ast::LocalWrite>();
        if (!returnNode) {
          diagnostic::emitInternalError("Unexpected node kind encountered");
        }
        if (returnNode->storedType() != funcType->returnType()) {
          if (!ctx.symbolTable.canImplicitlyConvert(returnNode->storedType(), funcType->returnType())) {
            ctx.diagnosticSink.emitAtElement(diagnostic::Code::ERROR_INCOMPATIBLE_TYPE,
                                             ctx.currentFile,
                                             returnNode->fullId(),
                                             "Cannot implicitly convert '{}' to '{}'.",
                                             returnNode->type()->name(),
                                             funcType->returnType()->name());
          }
          insertCast(funcType->returnType(), returnNode->child(), returnNode);
        }
      }
    }

    return decl;
  }

  namespace {
    bool registerDeclarations(Context& ctx, const ast::AST& ast) {
      std::unordered_map<std::string, ID> functionNames;
      bool failed = false;
      for (auto& declaration : ast.declarations) {
        try {
          if (functionNames.contains(declaration.name)) {
            ctx.diagnosticSink.emitAtElementNoThrow(diagnostic::Code::ERROR_DUPLICATE_FUNCTION_NAME,
                                                    ctx.currentFile,
                                                    FullID{declaration.id},
                                                    "Function '{}' is already defined.",
                                                    declaration.name);
            ctx.diagnosticSink.emitAtElementNoThrow(diagnostic::Code::ERROR_DUPLICATE_FUNCTION_NAME,
                                                    ctx.currentFile,
                                                    FullID{functionNames.at(declaration.name)},
                                                    "Function '{}' is already defined.",
                                                    declaration.name);
            failed = true;
            continue;
          }
          std::vector<types::TypePtr> paramTypes;
          for (const auto& param : declaration.parameters) {
            paramTypes.push_back(ctx.types.findTypeNamed(param.typeName));
          }
          types::TypePtr returnType = &types::EMPTY();
          if (declaration.returnValue) {
            returnType = ctx.types.findTypeNamed(declaration.returnValue->typeName);
          }
          ctx.symbolTable.addFunction(declaration.name, {paramTypes, returnType});
          functionNames[declaration.name] = declaration.id;
        } catch (const diagnostic::Panic&) {
          failed = true;
        }
      }
      return !failed;
    }

    Results<types::TypePtr> checkType(Context& ctx, ast::Dependency& dependency, const FullID& dependentId) {
      if (const auto t = checkType(ctx, &dependency.get()); t.has_value()) {
        // If a node has an empty output, it cannot be used as an input
        if (t == &types::EMPTY()) {
          // The dependency has no outputs, so we cannot use it as an argument
          ctx.diagnosticSink.emitAtElement(diagnostic::Code::ERROR_INCOMPATIBLE_TYPE,
                                           ctx.currentFile,
                                           dependentId,
                                           "Cannot depend on a node with no outputs.");
          return NoResult;
        }
        const auto type = *t;
        dependency.setType(type);
        return dependency.type();
      }
      return NoResult;
    }

    Results<types::TypePtr> checkType(Context&, ast::Constant* constant) {
      // This is dependent on the order of the types in Literal
      // TODO: Refactor this to be independent
      switch (constant->value().index()) {
        case 0:  // F64
          constant->setType(&types::F64());
          break;
        case 1:  // I8
          constant->setType(&types::I8());
          break;
        case 2:  // I16
          constant->setType(&types::I16());
          break;
        case 3:  // I32
          constant->setType(&types::I32());
          break;
        case 4:  // I64
          constant->setType(&types::I64());
          break;
        case 5:  // U8
          constant->setType(&types::U8());
          break;
        case 6:  // U16
          constant->setType(&types::U16());
          break;
        case 7:  // U32
          constant->setType(&types::U32());
          break;
        case 8:  // U64
          constant->setType(&types::U64());
          break;
        case 9:  // BOOL
          constant->setType(&types::BOOL());
          break;
        case 10:  // STR
          constant->setType(&types::STR());
          break;
        default:
          diagnostic::emitInternalError("Entered an impossible case");
          break;
      }
      return constant->type();
    }

    Results<types::TypePtr> checkType(Context& ctx, ast::BinaryOp* binary) {
      if (!checkType(ctx, binary->lhs(), binary->fullId()) || !checkType(ctx, binary->rhs(), binary->fullId())) {
        return NoResult;
      }

      const auto lhs = binary->lhs().type();
      const auto rhs = binary->rhs().type();

      const auto selectedOverload = ctx.symbolTable.selectOverload(lhs, binary->op(), rhs);
      if (!selectedOverload) {
        ctx.diagnosticSink.emitAtElement(diagnostic::Code::ERROR_OPERATOR_OVERLOAD_RESOLUTION_FAILED,
                                         ctx.currentFile,
                                         binary->fullId(),
                                         "No binary {} exists with operand types {}, {}.",
                                         stringify(binary->op()),
                                         lhs->name(),
                                         rhs->name());
      }
      binary->setDefinition(selectedOverload);
      auto [overloadLHS, overloadRHS] = selectedOverload->getParameters();
      if (overloadLHS != lhs) {
        insertCast(overloadLHS, binary->lhs(), binary);
      }
      if (overloadRHS != rhs) {
        insertCast(overloadRHS, binary->rhs(), binary);
      }
      return binary->type();
    }

    Results<types::TypePtr> checkType(Context& ctx, ast::UnaryOp* unary) {
      if (!checkType(ctx, unary->operand(), unary->fullId())) {
        return NoResult;
      }

      const auto operand = unary->operand().type();
      const auto selectedOverload = ctx.symbolTable.selectOverload(unary->op(), operand);
      if (!selectedOverload) {
        ctx.diagnosticSink.emitAtElement(diagnostic::Code::ERROR_OPERATOR_OVERLOAD_RESOLUTION_FAILED,
                                         ctx.currentFile,
                                         unary->fullId(),
                                         "No unary {} exists with operand type {}.",
                                         stringify(unary->op()),
                                         operand->name());
        return NoResult;
      }
      unary->setDefinition(selectedOverload);
      auto [overloadOp, _] = selectedOverload->getParameters();
      if (overloadOp != operand) {
        insertCast(overloadOp, unary->operand(), unary);
      }
      return unary->type();
    }

    Results<types::TypePtr> checkType(Context& ctx, ast::Cast* cast) {
      // TODO: Handle user-defined casts here
      return checkType(ctx, cast->operand(), cast->fullId());
    }

    Results<types::TypePtr> checkType(Context& ctx, ast::LocalWrite* write) {
      if (!checkType(ctx, write->child(), write->fullId())) {
        return NoResult;
      }
      auto type = write->child().type();
      write->setType(&types::EMPTY());
      if (write->variable() && ctx.symbolTable.addLocalVariable(write->variable(), type)) {
        return write->type();
      }

      diagnostic::emitInternalError("Encountered an invalid element ID.");
    }

    Results<types::TypePtr> checkType(Context& ctx, ast::LocalRead* read) {
      if (read->variable() == INVALID_ID) {
        diagnostic::emitInternalError("Encountered an invalid element ID.");
      }

      auto localType = ctx.symbolTable.getLocalVariableType(read->variable());
      read->setType(localType);
      if (!localType) {
        ctx.diagnosticSink.emitAtElement(
          diagnostic::Code::ERROR_CANNOT_DETERMINE_TYPE_OF_LOCAL, ctx.currentFile, read->fullId());
      }
      return localType;
    }

    Results<types::TypePtr> checkType(Context& ctx, ast::Call* call) {
      auto* funcType = ctx.symbolTable.getFunctionType(call->target());
      if (!funcType) {
        ctx.diagnosticSink.emitAtElement(diagnostic::Code::ERROR_UNDEFINED_FUNCTION,
                                         ctx.currentFile,
                                         call->fullId(),
                                         "Call to undefined function '{}'.",
                                         call->target());
        return NoResult;
      }
      if (call->arguments().size() != funcType->parameters().size()) {
        ctx.diagnosticSink.emitAtElement(diagnostic::Code::ERROR_WRONG_ARITY,
                                         ctx.currentFile,
                                         call->fullId(),
                                         "Function '{}' expects {} argument(s), but {} were provided.",
                                         call->target(),
                                         funcType->parameters().size(),
                                         call->arguments().size());
        return NoResult;
      }
      bool argsFailed = false;
      for (size_t i = 0; i < call->arguments().size(); ++i) {
        auto& arg = call->arguments()[i];
        try {
          if (!checkType(ctx, arg, call->fullId())) {
            argsFailed = true;
            continue;
          }
          const auto argType = arg.type();
          const auto expectedType = funcType->parameters()[i];
          if (argType != expectedType) {
            if (ctx.symbolTable.isMagicBuiltin(funcType)) {
              // Hack: Builtin functions have special internal logic that allows them to accept any input type
              // For now, this check passes magically
              // TODO: Refactor this logic once generics are implemented
              continue;
            }
            if (!ctx.symbolTable.canImplicitlyConvert(argType, expectedType)) {
              ctx.diagnosticSink.emitAtElement(diagnostic::Code::ERROR_INCOMPATIBLE_TYPE,
                                               ctx.currentFile,
                                               arg.fullId(),
                                               "Cannot implicitly convert '{}' to '{}'.",
                                               argType->name(),
                                               expectedType->name());
            }

            arg = ast::createDependency<ast::Cast>(expectedType, std::move(arg), call->fullId(), call->location());
          }
        } catch (const diagnostic::Panic&) {
          argsFailed = true;
        }
      }
      if (argsFailed) {
        return NoResult;
      }
      call->setType(funcType->returnType());
      return call->type();
    }

    Results<types::TypePtr> checkType(Context& ctx, ast::Conditional* conditional) {
      bool succeeded = true;
      if (!checkType(ctx, conditional->condition(), conditional->fullId())) {
        succeeded = false;
      } else {
        if (conditional->condition().type() != &types::BOOL()) {
          ctx.diagnosticSink.emitAtElement(diagnostic::Code::ERROR_INCOMPATIBLE_TYPE,
                                           ctx.currentFile,
                                           conditional->fullId(),
                                           "Condition requires a BOOL input, found '{}'",
                                           conditional->condition().type()->name());
          succeeded = false;
        }
      }
      for (auto& input : conditional->inputs()) {
        if (!checkType(ctx, input.node, conditional->fullId())) {
          succeeded = false;
        }
      }

      if (!succeeded) {
        // If the inputs failed, don't check the body
        return NoResult;
      }

      auto thenType = checkType(ctx, conditional->thenBody(), conditional->allInputs());
      auto elseType = checkType(ctx, conditional->elseBody(), conditional->allInputs());
      if (!thenType || !elseType) {
        return NoResult;
      }

      if (*thenType != *elseType) {
        ctx.diagnosticSink.emitAtElement(diagnostic::Code::ERROR_INCOMPATIBLE_TYPE,
                                         ctx.currentFile,
                                         conditional->fullId(),
                                         "then and else branch outputs are different types, types must be identical");

        return NoResult;
      }

      conditional->setType(*thenType);
      return thenType;
    }

    Results<types::TypePtr> checkType(Context& ctx, ast::Bundle* bundle) {
      bool succeeded = true;

      for (auto& child : bundle->children()) {
        if (!checkType(ctx, child, bundle->fullId())) {
          succeeded = false;
        }
      }

      if (!succeeded) {
        return NoResult;
      }

      std::vector<types::TypePtr> elements;
      std::ranges::transform(bundle->children(), std::back_inserter(elements), [](const auto& c) { return c.type(); });
      auto productType = ctx.types.addProduct(elements);
      bundle->setType(productType);
      return productType;
    }

    Results<types::TypePtr> checkType(Context& ctx, ast::Unbundle* unbundle) {
      if (!checkType(ctx, unbundle->child(), unbundle->fullId())) {
        return NoResult;
      }

      auto childType = unbundle->child().type();
      if (!childType->is<types::Product>()) {
        ctx.diagnosticSink.emitAtElement(diagnostic::Code::ERROR_INCOMPATIBLE_TYPE,
                                         ctx.currentFile,
                                         unbundle->fullId(),
                                         "Unbundle can only be used on product types, found {}",
                                         childType->name());
        return NoResult;
      }

      const auto* productType = childType->as<types::Product>();
      if (productType->count() <= unbundle->index()) {
        ctx.diagnosticSink.emitAtElement(diagnostic::Code::ERROR_INCOMPATIBLE_TYPE,
                                         ctx.currentFile,
                                         unbundle->fullId(),
                                         "Product type only has {} elements, attempted to unbundle element at {}",
                                         productType->count(),
                                         unbundle->index());
        return NoResult;
      }

      auto unbundledType = productType->at(unbundle->index());
      unbundle->setType(unbundledType);
      return unbundledType;
    }

    Results<types::TypePtr> checkType(Context& ctx, ast::SubGraph& graph, std::span<const ast::ScopeInput> inputs) {
      ctx.symbolTable.pushScope();
      FLUIR_SCOPE_EXIT { ctx.symbolTable.popScope(); };
      // Add all the input types as locals
      std::vector<types::TypePtr> inputTypes;
      for (auto& input : inputs) {
        auto inputType = input.node.type();
        inputTypes.push_back(inputType);
        ctx.symbolTable.addLocalVariable(input.innerId, inputType);
      }

      bool succeeded = true;
      for (auto& node : graph.sinks) {
        if (!checkType(ctx, node.get())) {
          succeeded = false;
        }
      }
      if (!succeeded) {
        return NoResult;
      }

      if (!graph.output) {
        return &types::EMPTY();
      }
      auto output = checkType(ctx, &*graph.output);
      return output;
    }

  }  // namespace
}  // namespace fluir
