#pragma once

#include "Tokenizer.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>
#include <sys/types.h>
#include <utility>
#include <vector>

enum class State_Space { REG, SREG, CONST, GLOBAL, LOCAL, PARAM, SHARED, TEX };

enum class Type {
  S8,
  S16,
  S32,
  S64,
  U8,
  U16,
  U32,
  U64,
  F16,
  F16X2,
  F32,
  F64,
  B8,
  B16,
  B32,
  B64,
  B128,
  PRED
};

enum class Opcode {
  ABS,
  CVTA,
  MEMBAR,
  SETP,
  VABSDIFF,
  ACTIVEMASK,
  DISCARD,
  MIN,
  SHF,
  VABSDIFF2,
  ADD,
  DIV,
  MMA,
  SHFL,
  VABSDIFF4,
  ADDC,
  DP2A,
  MOV,
  SHL,
  VADD,
  ALLOCA,
  DP4A,
  MOVMATRIX,
  SHR,
  VADD2,
  AND,
  ELECT,
  MUL,
  SIN,
  VADD4,
  APPLYPRIORITY,
  EX2,
  MUL24,
  SLCT,
  VAVRG2,
  ATOM,
  EXIT,
  MULTIMEM,
  SQRT,
  VAVRG4,
  BAR,
  FENCE,
  NANOSLEEP,
  ST,
  VMAD,
  BARRIER,
  FMA,
  NEG,
  STACKRESTORE,
  VMAX,
  BFE,
  FNS,
  NOT,
  STACKSAVE,
  VMAX2,
  BFI,
  GETCTARANK,
  OR,
  STMATRIX,
  VMAX4,
  BFIND,
  GRIDDEPCONTROL,
  PMEVENT,
  SUB,
  VMIN,
  BMSK,
  ISSPACEP,
  POPC,
  SUBC,
  VMIN2,
  BRA,
  ISTYPEP,
  PREFETCH,
  SULD,
  VMIN4,
  BREV,
  LD,
  PREFETCHU,
  SUQ,
  VOTE,
  BRKPT,
  LDMATRIX,
  PRMT,
  SURED,
  VSET,
  BRX,
  LDU,
  RCP,
  SUST,
  VSET2,
  CALL,
  LG2,
  RED,
  SZEXT,
  VSET4,
  CLZ,
  LOP3,
  REDUX,
  TANH,
  VSHL,
  CNOT,
  MAD,
  REM,
  TCGEN05,
  VSHR,
  COPYSIGN,
  MAD24,
  RET,
  TENSORMAP,
  VSUB,
  COS,
  MADC,
  RSQRT,
  TESTP,
  VSUB2,
  CLUSTERLAUNCHCONTROL,
  MAPA,
  SAD,
  TEX,
  VSUB4,
  CP,
  MATCH,
  SELP,
  TLD4,
  WGMMA,
  CREATEPOLICY,
  MAX,
  SET,
  TRAP,
  WMMA,
  CVT,
  MBARRIER,
  SETMAXNREG
};

enum Operand_Type { SCALAR, ADDRESS, VECTOR, ARRAY };

class Variable {
public:
  State_Space state_space;
  Type type;
  size_t vector_size;
  std::vector<size_t> array_dims;
  std::string name;
};

class Operand {
public:
  Operand_Type operand_type;

  Operand(Operand_Type type) : operand_type(type) {}

  virtual ~Operand() = default;
};

class Scalar_Operand : public Operand {
public:
  std::string name;

  Scalar_Operand() : Operand(Operand_Type::SCALAR) {}
};

class Address_Operand : public Operand {
public:
  std::string name;
  size_t offset;

  Address_Operand() : Operand(Operand_Type::ADDRESS) {}
};

class Statement { // future proofing
public:
  std::string label;

  virtual ~Statement() = default;
};

class Instruction : public Statement {
public:
  std::string predicate;
  bool negate_predicate;
  Opcode opcode;
  std::vector<std::string> modifiers;
  std::vector<std::unique_ptr<Operand>> operands;
};

class Function {
public:
  bool is_entry;
  std::string name;
  std::vector<Variable> parameters;
  std::vector<Variable> variables;
  std::vector<std::unique_ptr<Statement>> body;
};

class PTX_Module {
public:
  std::pair<uint16_t, uint16_t> version;
  std::vector<std::string> targets;
  uint32_t address_size;

  std::vector<Variable> variables;
  std::vector<Function> functions;
};

class Parser {
private:
  std::vector<Token> tokens;
  size_t pos;

  Token peek(size_t offset = 0);
  void advance(size_t count = 1);
  bool match(Token_Type type, size_t offset = 0);
  Token consume(Token_Type type = Token_Type::ANY);

  bool match_state_space();

  std::pair<uint16_t, uint16_t> parse_version();
  std::vector<std::string> parse_targets();
  uint16_t parse_address_size();

  std::vector<Variable> parse_variables();
  std::unique_ptr<Instruction> parse_instruction();
  Function parse_function();

public:
  Parser(const std::vector<Token> &tokens);

  PTX_Module parse();
};
