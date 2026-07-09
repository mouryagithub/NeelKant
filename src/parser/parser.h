#include "ast.h"

class Parser {
private:
    std::vector<Token> tokens;
    int current = 0;

    bool isAtEnd() const {
        return current >= tokens.size() || tokens[current].type == TokenType::END_OF_FILE;
    }

public:
    Parser(std::vector<Token> tokens) {
        this->tokens = tokens;
    }

    virtual ~Parser() = default;

    const Token& peek() const
    {
        if (isAtEnd())
            return tokens.back();

        return tokens[current];
    }

    const Token& advance()
    {
        if (!isAtEnd())
            current++;

        return tokens[current - 1];
    }

    const Token& previous() const
    {
        return tokens[current - 1];
    }
    
    Token consume(
        TokenType expectedType,
        const std::string& message
    ){};
    bool match(TokenType expectedType) {
        if (isAtEnd()) return false;
        if (tokens[current].type == expectedType) {
            advance();
            return true;
        }
        return false;
    }

    ASTNode* parse();

private:
    ASTNode* parseStatement();
    ASTNode* parseVarDecl(bool isConst, bool isDynamic);
    ASTNode* parseAssignment();
    ASTNode* parseBlock();
    ASTNode* parseIfStatement();
    ASTNode* parseWhileStatement();
    ASTNode* parseForStatement();
    ASTNode* parseDoWhileStatement();
    ASTNode* parseReturnStatement();
    ASTNode* parseCaseStatement();
    void synchronize();

    // ===== Expression Parser =====
    ExprASTNode* parseExpression();

    ExprASTNode* parseAssignmentExpression();

    ExprASTNode* parseLogicalOr();

    ExprASTNode* parseLogicalAnd();

    ExprASTNode* parseEquality();

    ExprASTNode* parseComparison();

    ExprASTNode* parseAddition();

    ExprASTNode* parseMultiplication();

    ExprASTNode* parseUnary();

    ExprASTNode* parsePostfix();

    ExprASTNode* parsePrimary();


    // ===== Function Parser =====
    ParameterNode* parseParameter();

    std::vector<ParameterNode*> parseParameterList();

    FunctionNode* parseFunction();

    ProgramNode* parseProgram();
};