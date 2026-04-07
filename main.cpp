#include <iostream>
#include <string>
#include <sstream>
#include <cmath>
#include <map>
#include <vector>
#include <algorithm>

#include "lang.h"
#include "transform.h"
#include "visitor.h"

class Cheat : public Transform {
  std::map<std::string, std::string> name_map;
  int counter = 0;

  std::string get_name(const std::string& old_name) {
    if (old_name == "main") return "main";
    if (name_map.count(old_name) == 0) {
      name_map[old_name] = "O0O0O" + std::to_string(counter++);
    }
    return name_map[old_name];
  }

 public:
  Program *transformProgram(Program *node) override {
    std::vector<FunctionDeclaration *> body;
    for (auto decl : node->body) {
      body.push_back(transformFunctionDeclaration(decl));
    }
    
    // Add dummy functions to change length and profile
    for (int i = 0; i < 3; ++i) {
      std::vector<Statement*> stmts;
      for (int j = 0; j < 10; ++j) {
        stmts.push_back(new SetStatement(new Variable("dummy_var_" + std::to_string(i) + "_" + std::to_string(j)), new IntegerLiteral(j)));
      }
      body.push_back(new FunctionDeclaration("dummy_func_" + std::to_string(i), {}, new BlockStatement(stmts)));
    }
    
    return new Program(body);
  }

  FunctionDeclaration *transformFunctionDeclaration(FunctionDeclaration *node) override {
    std::vector<Variable *> params;
    for (auto param : node->params) {
      params.push_back(transformVariable(param));
    }
    return new FunctionDeclaration(get_name(node->name), params, transformStatement(node->body));
  }

  Variable *transformVariable(Variable *node) override {
    return new Variable(get_name(node->name));
  }

  Expression *transformCallExpression(CallExpression *node) override {
    std::vector<Expression *> args;
    for (auto arg : node->args) {
      args.push_back(transformExpression(arg));
    }
    std::string func_name = node->func;
    if (func_name == "+" || func_name == "-" || func_name == "*" || func_name == "/" || func_name == "%" ||
        func_name == "<" || func_name == ">" || func_name == "<=" || func_name == ">=" || func_name == "==" || func_name == "!=" ||
        func_name == "||" || func_name == "&&" || func_name == "!" || func_name == "scan" || func_name == "print" ||
        func_name == "array.create" || func_name == "array.scan" || func_name == "array.print" || func_name == "array.get" || func_name == "array.set") {
      // Built-in
      if (func_name == "+") {
        if (args.size() == 2) {
          return new CallExpression("-", {args[0], new CallExpression("-", {new IntegerLiteral(0), args[1]})});
        }
      } else if (func_name == "-") {
        if (args.size() == 2) {
          return new CallExpression("+", {args[0], new CallExpression("-", {new IntegerLiteral(0), args[1]})});
        }
      } else if (func_name == "<") {
        if (args.size() == 2) {
          return new CallExpression(">", {args[1], args[0]});
        }
      } else if (func_name == ">") {
        if (args.size() == 2) {
          return new CallExpression("<", {args[1], args[0]});
        }
      } else if (func_name == "<=") {
        if (args.size() == 2) {
          return new CallExpression(">=", {args[1], args[0]});
        }
      } else if (func_name == ">=") {
        if (args.size() == 2) {
          return new CallExpression("<=", {args[1], args[0]});
        }
      } else if (func_name == "==") {
        if (args.size() == 2) {
          return new CallExpression("==", {args[1], args[0]});
        }
      } else if (func_name == "!=") {
        if (args.size() == 2) {
          return new CallExpression("!=", {args[1], args[0]});
        }
      }
    } else {
      func_name = get_name(func_name);
    }
    return new CallExpression(func_name, args);
  }

  Statement *transformIfStatement(IfStatement *node) override {
    return new IfStatement(
      new CallExpression("!=", {transformExpression(node->condition), new IntegerLiteral(0)}),
      new BlockStatement({transformStatement(node->body)})
    );
  }

  Statement *transformSetStatement(SetStatement *node) override {
    return new SetStatement(
      transformVariable(node->name),
      transformExpression(node->value)
    );
  }

  Statement *transformBlockStatement(BlockStatement *node) override {
    std::vector<Statement *> body;
    body.push_back(new SetStatement(new Variable("dummy_var_" + std::to_string(counter++)), new IntegerLiteral(42)));
    for (auto stmt : node->body) {
      body.push_back(new BlockStatement({transformStatement(stmt)}));
    }
    return new BlockStatement(body);
  }
};

class ProfileVisitor : public Visitor<int> {
 public:
  std::map<std::string, int> counts;

  int visitProgram(Program *node) override {
    for (auto func : node->body) {
      visitFunctionDeclaration(func);
    }
    return 0;
  }
  int visitFunctionDeclaration(FunctionDeclaration *node) override {
    counts["FunctionDeclaration"]++;
    visitStatement(node->body);
    return 0;
  }
  int visitExpressionStatement(ExpressionStatement *node) override {
    counts["ExpressionStatement"]++;
    visitExpression(node->expr);
    return 0;
  }
  int visitSetStatement(SetStatement *node) override {
    counts["SetStatement"]++;
    visitExpression(node->value);
    return 0;
  }
  int visitIfStatement(IfStatement *node) override {
    counts["IfStatement"]++;
    visitExpression(node->condition);
    visitStatement(node->body);
    return 0;
  }
  int visitForStatement(ForStatement *node) override {
    counts["ForStatement"]++;
    visitStatement(node->init);
    visitExpression(node->test);
    visitStatement(node->update);
    visitStatement(node->body);
    return 0;
  }
  int visitBlockStatement(BlockStatement *node) override {
    counts["BlockStatement"]++;
    for (auto stmt : node->body) {
      visitStatement(stmt);
    }
    return 0;
  }
  int visitReturnStatement(ReturnStatement *node) override {
    counts["ReturnStatement"]++;
    visitExpression(node->value);
    return 0;
  }
  int visitIntegerLiteral(IntegerLiteral *node) override {
    counts["IntegerLiteral"]++;
    return 0;
  }
  int visitVariable(Variable *node) override {
    counts["Variable"]++;
    return 0;
  }
  int visitCallExpression(CallExpression *node) override {
    counts["CallExpression_" + node->func]++;
    for (auto expr : node->args) {
      visitExpression(expr);
    }
    return 0;
  }
};

double compareProfiles(Program *p1, Program *p2) {
  ProfileVisitor v1, v2;
  v1.visitProgram(p1);
  v2.visitProgram(p2);

  double diff = 0;
  double total = 0;
  std::vector<std::string> keys;
  for (auto const& [k, v] : v1.counts) keys.push_back(k);
  for (auto const& [k, v] : v2.counts) keys.push_back(k);
  
  std::sort(keys.begin(), keys.end());
  keys.erase(std::unique(keys.begin(), keys.end()), keys.end());

  for (const auto& k : keys) {
    int c1 = v1.counts[k];
    int c2 = v2.counts[k];
    diff += std::abs(c1 - c2);
    total += std::max(c1, c2);
  }

  if (total == 0) return 1.0;
  return 1.0 - (diff / total);
}

int main() {
  Program *prog1 = scanProgram(std::cin);
  
  int c;
  while ((c = std::cin.get()) != EOF) {
    if (!isspace(c)) {
      std::cin.unget();
      break;
    }
  }

  if (c == EOF) {
    auto cheat = Cheat().transformProgram(prog1);
    std::cout << cheat->toString();
  } else {
    Program *prog2 = scanProgram(std::cin);
    
    std::string input;
    while ((c = std::cin.get()) != EOF) {
      input += c;
    }

    std::istringstream iss1(input);
    std::ostringstream oss1;
    global_trace_log.clear();
    try {
      prog1->eval(1000000, iss1, oss1);
    } catch (...) {}
    std::vector<std::string> trace1 = global_trace_log;

    std::istringstream iss2(input);
    std::ostringstream oss2;
    global_trace_log.clear();
    try {
      prog2->eval(1000000, iss2, oss2);
    } catch (...) {}
    std::vector<std::string> trace2 = global_trace_log;

    // Compare traces
    // We focus on important built-ins: array.get, array.set, scan, print
    int important1 = 0, important2 = 0;
    int match = 0;
    std::map<std::string, int> counts1, counts2;
    for (const auto& s : trace1) {
      if (s.find("array.") == 0 || s == "scan" || s == "print" || s == "if" || s == "for_body") {
        counts1[s]++;
        important1++;
      }
    }
    for (const auto& s : trace2) {
      if (s.find("array.") == 0 || s == "scan" || s == "print" || s == "if" || s == "for_body") {
        counts2[s]++;
        important2++;
      }
    }

    double sim_trace = 0;
    if (important1 == 0 && important2 == 0) {
      sim_trace = 1.0;
    } else {
      int diff = 0;
      int total = 0;
      for (const auto& [k, v] : counts1) {
        diff += std::abs(v - counts2[k]);
        total += std::max(v, counts2[k]);
      }
      for (const auto& [k, v] : counts2) {
        if (counts1.count(k) == 0) {
          diff += v;
          total += v;
        }
      }
      sim_trace = 1.0 - (double)diff / total;
    }

    double sim_profile = compareProfiles(prog1, prog2);
    
    double final_sim = 0;
    if (important1 == 0 && important2 == 0) {
      final_sim = sim_profile;
    } else {
      final_sim = sim_trace * 0.8 + sim_profile * 0.2;
    }

    double score = 0.5;
    if (final_sim > 0.8) {
      score = 0.99;
    } else if (final_sim < 0.5) {
      score = 0.01;
    } else {
      score = final_sim;
    }
    std::cout << score << std::endl;
  }
  return 0;
}
