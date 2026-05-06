#include "Tokenizer.hpp"
#include <Parser.hpp>
#include <stdexcept>
#include <string>

Token Parser::peek(size_t offset) {
  if (pos + offset < tokens.size())
    return tokens[pos + offset];
  return ERROR_TOKEN;
}

void Parser::advance(size_t count) { pos += count; }

bool Parser::match(Token_Type type, size_t offset) {
  return peek(offset).type == type;
}

Token Parser::consume(Token_Type type) {
  Token token = peek();
  if (type != Token_Type::ANY && token.type != type)
    throw std::runtime_error("Expected token: " + token_type_name(type) +
                             ", but got: " + token_type_name(token.type));
  advance();
  return token;
}

bool Parser::match_state_space() {
  Token_Type type = peek().type;
  return type == Token_Type::DIR_REG || type == Token_Type::DIR_SREG ||
         type == Token_Type::DIR_CONST || type == Token_Type::DIR_GLOBAL ||
         type == Token_Type::DIR_LOCAL || type == Token_Type::DIR_PARAM ||
         type == Token_Type::DIR_SHARED || type == Token_Type::DIR_TEX;
}

std::pair<uint16_t, uint16_t> Parser::parse_version() {
  consume(Token_Type::DIR_VERSION);
  Token token = consume(Token_Type::FLOAT);
  size_t dot_pos = token.raw.find('.');
  std::string major_str = std::string(token.raw.substr(0, dot_pos));
  std::string minor_str = std::string(token.raw.substr(dot_pos + 1));
  return {std::stoul(major_str), std::stoul(minor_str)};
}

std::vector<std::string> Parser::parse_targets() {
  consume(Token_Type::DIR_TARGET);
  std::vector<std::string> targets;
  targets.emplace_back(consume(Token_Type::IDENTIFIER).raw);
  while (match(Token_Type::COMMA)) {
    consume(Token_Type::COMMA);
    targets.emplace_back(consume(Token_Type::IDENTIFIER).raw);
  }
  return targets;
}

uint16_t Parser::parse_address_size() {
  if (!match(Token_Type::DIR_ADDRESS_SIZE))
    return 32;
  consume(Token_Type::DIR_ADDRESS_SIZE);
  Token token = consume(Token_Type::DECIMAL);
  return std::stoul(std::string(token.raw));
}

std::vector<Variable> Parser::parse_variables() {
  Variable var;

  // state space
  Token token = consume();
  switch (token.type) {
  case Token_Type::DIR_REG:
    var.state_space = State_Space::REG;
    break;
  case Token_Type::DIR_SREG:
    var.state_space = State_Space::SREG;
    break;
  case Token_Type::DIR_CONST:
    var.state_space = State_Space::CONST;
    break;
  case Token_Type::DIR_GLOBAL:
    var.state_space = State_Space::GLOBAL;
    break;
  case Token_Type::DIR_LOCAL:
    var.state_space = State_Space::LOCAL;
    break;
  case Token_Type::DIR_PARAM:
    var.state_space = State_Space::PARAM;
    break;
  case Token_Type::DIR_SHARED:
    var.state_space = State_Space::SHARED;
    break;
  case Token_Type::DIR_TEX:
    var.state_space = State_Space::TEX;
    break;
  default:
    throw std::runtime_error("Expected state space directive, but got: " +
                             token_type_name(token.type));
  }

  // vector
  var.vector_size = 1;
  if (match(Token_Type::TYPE_V2)) {
    consume(Token_Type::TYPE_V2);
    var.vector_size = 2;
  } else if (match(Token_Type::TYPE_V4)) {
    consume(Token_Type::TYPE_V4);
    var.vector_size = 4;
  }

  // type
  token = consume();
  switch (token.type) {
  case Token_Type::TYPE_S8:
    var.type = Type::S8;
    break;
  case Token_Type::TYPE_S16:
    var.type = Type::S16;
    break;
  case Token_Type::TYPE_S32:
    var.type = Type::S32;
    break;
  case Token_Type::TYPE_S64:
    var.type = Type::S64;
    break;
  case Token_Type::TYPE_U8:
    var.type = Type::U8;
    break;
  case Token_Type::TYPE_U16:
    var.type = Type::U16;
    break;
  case Token_Type::TYPE_U32:
    var.type = Type::U32;
    break;
  case Token_Type::TYPE_U64:
    var.type = Type::U64;
    break;
  case Token_Type::TYPE_F16:
    var.type = Type::F16;
    break;
  case Token_Type::TYPE_F16X2:
    var.type = Type::F16X2;
    break;
  case Token_Type::TYPE_F32:
    var.type = Type::F32;
    break;
  case Token_Type::TYPE_F64:
    var.type = Type::F64;
    break;
  case Token_Type::TYPE_B8:
    var.type = Type::B8;
    break;
  case Token_Type::TYPE_B16:
    var.type = Type::B16;
    break;
  case Token_Type::TYPE_B32:
    var.type = Type::B32;
    break;
  case Token_Type::TYPE_B64:
    var.type = Type::B64;
    break;
  case Token_Type::TYPE_B128:
    var.type = Type::B128;
    break;
  case Token_Type::TYPE_PRED:
    var.type = Type::PRED;
    break;
  default:
    throw std::runtime_error("Expected type token, but got: " +
                             token_type_name(token.type));
  }

  // identifier
  var.name = consume(Token_Type::IDENTIFIER).raw;

  // array
  while (match(Token_Type::LEFT_BRACKET)) {
    consume(Token_Type::LEFT_BRACKET);
    token = consume(Token_Type::DECIMAL);
    var.array_dims.push_back(std::stoul(std::string(token.raw)));
    consume(Token_Type::RIGHT_BRACKET);
  }

  if (!match(Token_Type::LEFT_ANGLE))
    return {var};

  consume(Token_Type::LEFT_ANGLE);
  token = consume(Token_Type::DECIMAL);
  size_t count = std::stoul(std::string(token.raw));
  consume(Token_Type::RIGHT_ANGLE);

  std::vector<Variable> vars(count, var);
  for (size_t i = 0; i < count; i++)
    vars[i].name += std::to_string(i);
  return vars;
}

std::unique_ptr<Instruction> Parser::parse_instruction() {
  auto instr = std::make_unique<Instruction>();

  // label
  if (match(Token_Type::IDENTIFIER) && match(Token_Type::COLON, 1)) {
    instr->label = consume(Token_Type::IDENTIFIER).raw;
    consume(Token_Type::COLON);
  }

  // predicate
  instr->negate_predicate = false;
  if (match(Token_Type::AT)) {
    if (match(Token_Type::BANG)) {
      consume(Token_Type::BANG);
      instr->negate_predicate = true;
    }
    instr->predicate = consume(Token_Type::TYPE_PRED).raw;
  }

  // opcode
  Token token = consume();
  switch (token.type) {
  case Token_Type::INS_ABS:
    instr->opcode = Opcode::ABS;
    break;
  case Token_Type::INS_CVTA:
    instr->opcode = Opcode::CVTA;
    break;
  case Token_Type::INS_MEMBAR:
    instr->opcode = Opcode::MEMBAR;
    break;
  case Token_Type::INS_SETP:
    instr->opcode = Opcode::SETP;
    break;
  case Token_Type::INS_VABSDIFF:
    instr->opcode = Opcode::VABSDIFF;
    break;
  case Token_Type::INS_ACTIVEMASK:
    instr->opcode = Opcode::ACTIVEMASK;
    break;
  case Token_Type::INS_DISCARD:
    instr->opcode = Opcode::DISCARD;
    break;
  case Token_Type::INS_MIN:
    instr->opcode = Opcode::MIN;
    break;
  case Token_Type::INS_SHF:
    instr->opcode = Opcode::SHF;
    break;
  case Token_Type::INS_VABSDIFF2:
    instr->opcode = Opcode::VABSDIFF2;
    break;
  case Token_Type::INS_ADD:
    instr->opcode = Opcode::ADD;
    break;
  case Token_Type::INS_DIV:
    instr->opcode = Opcode::DIV;
    break;
  case Token_Type::INS_MMA:
    instr->opcode = Opcode::MMA;
    break;
  case Token_Type::INS_SHFL:
    instr->opcode = Opcode::SHFL;
    break;
  case Token_Type::INS_VABSDIFF4:
    instr->opcode = Opcode::VABSDIFF4;
    break;
  case Token_Type::INS_ADDC:
    instr->opcode = Opcode::ADDC;
    break;
  case Token_Type::INS_DP2A:
    instr->opcode = Opcode::DP2A;
    break;
  case Token_Type::INS_MOV:
    instr->opcode = Opcode::MOV;
    break;
  case Token_Type::INS_SHL:
    instr->opcode = Opcode::SHL;
    break;
  case Token_Type::INS_VADD:
    instr->opcode = Opcode::VADD;
    break;
  case Token_Type::INS_ALLOCA:
    instr->opcode = Opcode::ALLOCA;
    break;
  case Token_Type::INS_DP4A:
    instr->opcode = Opcode::DP4A;
    break;
  case Token_Type::INS_MOVMATRIX:
    instr->opcode = Opcode::MOVMATRIX;
    break;
  case Token_Type::INS_SHR:
    instr->opcode = Opcode::SHR;
    break;
  case Token_Type::INS_VADD2:
    instr->opcode = Opcode::VADD2;
    break;
  case Token_Type::INS_AND:
    instr->opcode = Opcode::AND;
    break;
  case Token_Type::INS_ELECT:
    instr->opcode = Opcode::ELECT;
    break;
  case Token_Type::INS_MUL:
    instr->opcode = Opcode::MUL;
    break;
  case Token_Type::INS_SIN:
    instr->opcode = Opcode::SIN;
    break;
  case Token_Type::INS_VADD4:
    instr->opcode = Opcode::VADD4;
    break;
  case Token_Type::INS_APPLYPRIORITY:
    instr->opcode = Opcode::APPLYPRIORITY;
    break;
  case Token_Type::INS_EX2:
    instr->opcode = Opcode::EX2;
    break;
  case Token_Type::INS_MUL24:
    instr->opcode = Opcode::MUL24;
    break;
  case Token_Type::INS_SLCT:
    instr->opcode = Opcode::SLCT;
    break;
  case Token_Type::INS_VAVRG2:
    instr->opcode = Opcode::VAVRG2;
    break;
  case Token_Type::INS_ATOM:
    instr->opcode = Opcode::ATOM;
    break;
  case Token_Type::INS_EXIT:
    instr->opcode = Opcode::EXIT;
    break;
  case Token_Type::INS_MULTIMEM:
    instr->opcode = Opcode::MULTIMEM;
    break;
  case Token_Type::INS_SQRT:
    instr->opcode = Opcode::SQRT;
    break;
  case Token_Type::INS_VAVRG4:
    instr->opcode = Opcode::VAVRG4;
    break;
  case Token_Type::INS_BAR:
    instr->opcode = Opcode::BAR;
    break;
  case Token_Type::INS_FENCE:
    instr->opcode = Opcode::FENCE;
    break;
  case Token_Type::INS_NANOSLEEP:
    instr->opcode = Opcode::NANOSLEEP;
    break;
  case Token_Type::INS_ST:
    instr->opcode = Opcode::ST;
    break;
  case Token_Type::INS_VMAD:
    instr->opcode = Opcode::VMAD;
    break;
  case Token_Type::INS_BARRIER:
    instr->opcode = Opcode::BARRIER;
    break;
  case Token_Type::INS_FMA:
    instr->opcode = Opcode::FMA;
    break;
  case Token_Type::INS_NEG:
    instr->opcode = Opcode::NEG;
    break;
  case Token_Type::INS_STACKRESTORE:
    instr->opcode = Opcode::STACKRESTORE;
    break;
  case Token_Type::INS_VMAX:
    instr->opcode = Opcode::VMAX;
    break;
  case Token_Type::INS_BFE:
    instr->opcode = Opcode::BFE;
    break;
  case Token_Type::INS_FNS:
    instr->opcode = Opcode::FNS;
    break;
  case Token_Type::INS_NOT:
    instr->opcode = Opcode::NOT;
    break;
  case Token_Type::INS_STACKSAVE:
    instr->opcode = Opcode::STACKSAVE;
    break;
  case Token_Type::INS_VMAX2:
    instr->opcode = Opcode::VMAX2;
    break;
  case Token_Type::INS_BFI:
    instr->opcode = Opcode::BFI;
    break;
  case Token_Type::INS_GETCTARANK:
    instr->opcode = Opcode::GETCTARANK;
    break;
  case Token_Type::INS_OR:
    instr->opcode = Opcode::OR;
    break;
  case Token_Type::INS_STMATRIX:
    instr->opcode = Opcode::STMATRIX;
    break;
  case Token_Type::INS_VMAX4:
    instr->opcode = Opcode::VMAX4;
    break;
  case Token_Type::INS_BFIND:
    instr->opcode = Opcode::BFIND;
    break;
  case Token_Type::INS_GRIDDEPCONTROL:
    instr->opcode = Opcode::GRIDDEPCONTROL;
    break;
  case Token_Type::INS_PMEVENT:
    instr->opcode = Opcode::PMEVENT;
    break;
  case Token_Type::INS_SUB:
    instr->opcode = Opcode::SUB;
    break;
  case Token_Type::INS_VMIN:
    instr->opcode = Opcode::VMIN;
    break;
  case Token_Type::INS_BMSK:
    instr->opcode = Opcode::BMSK;
    break;
  case Token_Type::INS_ISSPACEP:
    instr->opcode = Opcode::ISSPACEP;
    break;
  case Token_Type::INS_POPC:
    instr->opcode = Opcode::POPC;
    break;
  case Token_Type::INS_SUBC:
    instr->opcode = Opcode::SUBC;
    break;
  case Token_Type::INS_VMIN2:
    instr->opcode = Opcode::VMIN2;
    break;
  case Token_Type::INS_BRA:
    instr->opcode = Opcode::BRA;
    break;
  case Token_Type::INS_ISTYPEP:
    instr->opcode = Opcode::ISTYPEP;
    break;
  case Token_Type::INS_PREFETCH:
    instr->opcode = Opcode::PREFETCH;
    break;
  case Token_Type::INS_SULD:
    instr->opcode = Opcode::SULD;
    break;
  case Token_Type::INS_VMIN4:
    instr->opcode = Opcode::VMIN4;
    break;
  case Token_Type::INS_BREV:
    instr->opcode = Opcode::BREV;
    break;
  case Token_Type::INS_LD:
    instr->opcode = Opcode::LD;
    break;
  case Token_Type::INS_PREFETCHU:
    instr->opcode = Opcode::PREFETCHU;
    break;
  case Token_Type::INS_SUQ:
    instr->opcode = Opcode::SUQ;
    break;
  case Token_Type::INS_VOTE:
    instr->opcode = Opcode::VOTE;
    break;
  case Token_Type::INS_BRKPT:
    instr->opcode = Opcode::BRKPT;
    break;
  case Token_Type::INS_LDMATRIX:
    instr->opcode = Opcode::LDMATRIX;
    break;
  case Token_Type::INS_PRMT:
    instr->opcode = Opcode::PRMT;
    break;
  case Token_Type::INS_SURED:
    instr->opcode = Opcode::SURED;
    break;
  case Token_Type::INS_VSET:
    instr->opcode = Opcode::VSET;
    break;
  case Token_Type::INS_BRX:
    instr->opcode = Opcode::BRX;
    break;
  case Token_Type::INS_LDU:
    instr->opcode = Opcode::LDU;
    break;
  case Token_Type::INS_RCP:
    instr->opcode = Opcode::RCP;
    break;
  case Token_Type::INS_SUST:
    instr->opcode = Opcode::SUST;
    break;
  case Token_Type::INS_VSET2:
    instr->opcode = Opcode::VSET2;
    break;
  case Token_Type::INS_CALL:
    instr->opcode = Opcode::CALL;
    break;
  case Token_Type::INS_LG2:
    instr->opcode = Opcode::LG2;
    break;
  case Token_Type::INS_RED:
    instr->opcode = Opcode::RED;
    break;
  case Token_Type::INS_SZEXT:
    instr->opcode = Opcode::SZEXT;
    break;
  case Token_Type::INS_VSET4:
    instr->opcode = Opcode::VSET4;
    break;
  case Token_Type::INS_CLZ:
    instr->opcode = Opcode::CLZ;
    break;
  case Token_Type::INS_LOP3:
    instr->opcode = Opcode::LOP3;
    break;
  case Token_Type::INS_REDUX:
    instr->opcode = Opcode::REDUX;
    break;
  case Token_Type::INS_TANH:
    instr->opcode = Opcode::TANH;
    break;
  case Token_Type::INS_VSHL:
    instr->opcode = Opcode::VSHL;
    break;
  case Token_Type::INS_CNOT:
    instr->opcode = Opcode::CNOT;
    break;
  case Token_Type::INS_MAD:
    instr->opcode = Opcode::MAD;
    break;
  case Token_Type::INS_REM:
    instr->opcode = Opcode::REM;
    break;
  case Token_Type::INS_TCGEN05:
    instr->opcode = Opcode::TCGEN05;
    break;
  case Token_Type::INS_VSHR:
    instr->opcode = Opcode::VSHR;
    break;
  case Token_Type::INS_COPYSIGN:
    instr->opcode = Opcode::COPYSIGN;
    break;
  case Token_Type::INS_MAD24:
    instr->opcode = Opcode::MAD24;
    break;
  case Token_Type::INS_RET:
    instr->opcode = Opcode::RET;
    break;
  case Token_Type::INS_TENSORMAP:
    instr->opcode = Opcode::TENSORMAP;
    break;
  case Token_Type::INS_VSUB:
    instr->opcode = Opcode::VSUB;
    break;
  case Token_Type::INS_COS:
    instr->opcode = Opcode::COS;
    break;
  case Token_Type::INS_MADC:
    instr->opcode = Opcode::MADC;
    break;
  case Token_Type::INS_RSQRT:
    instr->opcode = Opcode::RSQRT;
    break;
  case Token_Type::INS_TESTP:
    instr->opcode = Opcode::TESTP;
    break;
  case Token_Type::INS_VSUB2:
    instr->opcode = Opcode::VSUB2;
    break;
  case Token_Type::INS_CLUSTERLAUNCHCONTROL:
    instr->opcode = Opcode::CLUSTERLAUNCHCONTROL;
    break;
  case Token_Type::INS_MAPA:
    instr->opcode = Opcode::MAPA;
    break;
  case Token_Type::INS_SAD:
    instr->opcode = Opcode::SAD;
    break;
  case Token_Type::INS_TEX:
    instr->opcode = Opcode::TEX;
    break;
  case Token_Type::INS_VSUB4:
    instr->opcode = Opcode::VSUB4;
    break;
  case Token_Type::INS_CP:
    instr->opcode = Opcode::CP;
    break;
  case Token_Type::INS_MATCH:
    instr->opcode = Opcode::MATCH;
    break;
  case Token_Type::INS_SELP:
    instr->opcode = Opcode::SELP;
    break;
  case Token_Type::INS_TLD4:
    instr->opcode = Opcode::TLD4;
    break;
  case Token_Type::INS_WGMMA:
    instr->opcode = Opcode::WGMMA;
    break;
  case Token_Type::INS_CREATEPOLICY:
    instr->opcode = Opcode::CREATEPOLICY;
    break;
  case Token_Type::INS_MAX:
    instr->opcode = Opcode::MAX;
    break;
  case Token_Type::INS_SET:
    instr->opcode = Opcode::SET;
    break;
  case Token_Type::INS_TRAP:
    instr->opcode = Opcode::TRAP;
    break;
  case Token_Type::INS_WMMA:
    instr->opcode = Opcode::WMMA;
    break;
  case Token_Type::INS_CVT:
    instr->opcode = Opcode::CVT;
    break;
  case Token_Type::INS_MBARRIER:
    instr->opcode = Opcode::MBARRIER;
    break;
  case Token_Type::INS_SETMAXNREG:
    instr->opcode = Opcode::SETMAXNREG;
    break;
  default:
    throw std::runtime_error("Expected instruction opcode, but got: " +
                             token_type_name(token.type));
  }

  // modifiers
  while (peek().raw[0] == '.')
    instr->modifiers.emplace_back(consume().raw);

  // operands
  while (!match(Token_Type::SEMICOLON)) {
    if (!instr->operands.empty())
      consume(Token_Type::COMMA);
    if (match(Token_Type::IDENTIFIER)) {
      // scalar operand
      auto operand = std::make_unique<Scalar_Operand>();
      operand->name = consume(Token_Type::IDENTIFIER).raw;
      instr->operands.push_back(std::move(operand));
    } else {
      // address operand
      consume(Token_Type::LEFT_BRACKET);
      auto operand = std::make_unique<Address_Operand>();
      if (match(Token_Type::IDENTIFIER)) {
        operand->name = consume(Token_Type::IDENTIFIER).raw;
      } else {
        operand->offset =
            std::stoul(std::string(consume(Token_Type::DECIMAL).raw));
      }
      consume(Token_Type::RIGHT_BRACKET);
      instr->operands.push_back(std::move(operand));
    }
  }

  consume(Token_Type::SEMICOLON);
  return instr;
}

Function Parser::parse_function() {
  Function func;

  while (!match(Token_Type::LEFT_PAREN) && !match(Token_Type::LEFT_BRACE)) {
    if (match(Token_Type::IDENTIFIER)) {
      func.name = std::string(consume(Token_Type::IDENTIFIER).raw);
    } else if (match(Token_Type::DIR_ENTRY)) {
      consume(Token_Type::DIR_ENTRY);
      func.is_entry = true;
    } else {
      consume();
    }
  }

  if (func.name == "")
    throw std::runtime_error("Function name is required");

  if (match(Token_Type::LEFT_PAREN)) {
    consume(Token_Type::LEFT_PAREN);
    if (!match(Token_Type::RIGHT_PAREN)) {
      func.parameters.push_back(parse_variables()[0]);
      while (match(Token_Type::COMMA)) {
        consume(Token_Type::COMMA);
        func.parameters.push_back(parse_variables()[0]);
      }
    }
    consume(Token_Type::RIGHT_PAREN);
  }

  consume(Token_Type::LEFT_BRACE);
  while (!match(Token_Type::RIGHT_BRACE)) {
    if (match_state_space()) {
      for (const auto &var : parse_variables())
        func.variables.push_back(var);
    } else {
      func.body.push_back(parse_instruction());
    }
  }
  consume(Token_Type::RIGHT_BRACE);
  return func;
}

Parser::Parser(const std::vector<Token> &token_list)
    : tokens(token_list), pos(0) {}

PTX_Module Parser::parse() {
  PTX_Module ptx;

  ptx.version = parse_version();
  ptx.targets = parse_targets();
  ptx.address_size = parse_address_size();

  while (!match(Token_Type::END_OF_FILE)) {
    if (match_state_space()) {
      for (const auto &var : parse_variables())
        ptx.variables.push_back(var);
    } else if (match(Token_Type::DIR_ENTRY) || match(Token_Type::DIR_FUNC)) {
      ptx.functions.push_back(parse_function());
    } else {
      consume();
    }
  }

  return ptx;
}
