#include "parser.h"

ASTNode* Parser::parseStatement() {
    Token currentToken = peek();

    switch (currentToken.type) {
        case TokenType::VAR:
            advance();
            return parseVarDecl(false, true);

        case TokenType::CONST:
            advance();
            return parseVarDecl(true, false);

        case TokenType::IF:
            advance();
            return parseIfStatement();

        case TokenType::WHILE:
            advance();
            return parseWhileStatement();

        case TokenType::DO:
            advance();
            return parseDoWhileStatement();

        case TokenType::FOR:
            advance();
            return parseForStatement();

        case TokenType::CASE:
            advance();
            return parseCaseStatement();

        case TokenType::RETURN:
            advance();
            return parseReturnStatement();

        case TokenType::LBRACE:
            // Allows standalone block scopes inside code bodies
            return parseBlock();

        case TokenType::IDENTIFIER: {
            bool isDeclaration = false;
            if (current + 1 < tokens.size()) {
                TokenType nextType = tokens[current + 1].type;
                if (nextType == TokenType::COLON || nextType == TokenType::COMMA) {
                    isDeclaration = true;
                }
            }
            if (isDeclaration) {
                return parseVarDecl(false, false);
            }
            return parseAssignment();
        }

        default:
            return nullptr;
    }
}

ASTNode* Parser::parseVarDecl(bool isConst, bool isDynamic) {
    std::vector<std::string> names;

    if (peek().type == TokenType::IDENTIFIER) {
        names.push_back(advance().value);
    }

    while (match(TokenType::COMMA)) {
        if (peek().type == TokenType::IDENTIFIER) {
            names.push_back(advance().value);
        }
    }

    std::string type = "variant";
    int arraySize = -1;

    if (!isDynamic) {
        match(TokenType::COLON);
        if (peek().type != TokenType::ASSIGN && peek().type != TokenType::SEMICOLON) {
            type = advance().value;
        }

        if (match(TokenType::LBRACKET)) {
            arraySize = std::stoi(advance().value);
            match(TokenType::RBRACKET);
        }
    }

    ASTNode* initialValue = nullptr;
    if (match(TokenType::ASSIGN)) {
        initialValue = parseExpression(); 
    }

    match(TokenType::SEMICOLON);

    std::vector<ASTNode*> declNodes;
    for (size_t i = 0; i < names.size(); i++) {
        ASTNode* nodeValue = (i == 0 || initialValue == nullptr) ? initialValue : initialValue->clone();
        declNodes.push_back(new VarDecLastNode(names[i], type, arraySize, isConst, nodeValue));
    }

    if (declNodes.size() == 1) {
        return declNodes[0];
    }
    return new BlockStmtASTNode(declNodes);
}

ASTNode* Parser::parseAssignment(){
    std::string name;
    ASTNode* assignment = nullptr;
    if(peek().type == TokenType::IDENTIFIER){
        name = advance().value;
    }
    if(match(TokenType::ASSIGN)){
        ASTNode* expression = parseExpression();
        if(match(TokenType::SEMICOLON)){
            assignment = new AssignmentStmtASTNode(name,expression);
        }else{
            delete expression;
        }
    }
    return assignment;
}

ASTNode* Parser::parseBlock(){
    std::vector<ASTNode*>statements;
    if(match(TokenType::LBRACE)){
        while(peek().type != TokenType::RBRACE && peek().type != TokenType::END_OF_FILE){
            ASTNode* stmt = parseStatement();
            if(stmt != nullptr) statements.push_back(stmt);
        }
        if(match(TokenType::RBRACE)){
            return new BlockStmtASTNode(statements);
        }
        else{
            for (size_t i = 0; i < statements.size(); i++) {
            delete statements[i];
        }
        return nullptr;
        }
    }
    else{
        return nullptr;
    }
}

ASTNode* Parser::parseWhileStatement() {
    if (!match(TokenType::LPAREN)) {
        return nullptr;
    }

    ASTNode* condition = parseExpression();
    if (condition == nullptr) {
        return nullptr;
    }

    if (!match(TokenType::RPAREN)) {
        delete condition;
        return nullptr;
    }

    ASTNode* body = parseBlock();
    if (body == nullptr) {
        delete condition;
        return nullptr;
    }

    return new WhileStmtASTNode(condition, body);
}

ASTNode* Parser::parseDoWhileStatement() {
    ASTNode* body = parseBlock();
    if (body == nullptr) {
        return nullptr;
    }

    if (!match(TokenType::WHILE)) {
        delete body;
        return nullptr;
    }

    if (!match(TokenType::LPAREN)) {
        delete body;
        return nullptr;
    }

    ASTNode* condition = parseExpression();
    if (condition == nullptr) {
        delete body;
        return nullptr;
    }

    if (!match(TokenType::RPAREN)) {
        delete body;
        delete condition;
        return nullptr;
    }

    if (!match(TokenType::SEMICOLON)) {
        delete body;
        delete condition;
        return nullptr;
    }

    return new DoWhileStmtASTNode(body, condition);
}

ASTNode* Parser::parseForStatement() {
    if (!match(TokenType::LPAREN)) {
        return nullptr;
    }

    // 1. Parse initialization (parseVarDecl automatically consumes its trailing ';')
    ASTNode* init = parseVarDecl(false, false);
    if (init == nullptr) {
        return nullptr;
    }

    // 2. Parse termination condition
    ASTNode* cond = parseExpression();
    if (cond == nullptr) {
        delete init;
        return nullptr;
    }

    if (!match(TokenType::SEMICOLON)) {
        delete init;
        delete cond;
        return nullptr;
    }

    // 3. Parse increment expression inline to bypass the parseAssignment() semicolon check
    if (peek().type != TokenType::IDENTIFIER) {
        delete init;
        delete cond;
        return nullptr;
    }
    std::string incName = advance().value;

    if (!match(TokenType::ASSIGN)) {
        delete init;
        delete cond;
        return nullptr;
    }

    ASTNode* incExpr = parseExpression();
    if (incExpr == nullptr) {
        delete init;
        delete cond;
        return nullptr;
    }
    ASTNode* inc = new AssignmentStmtASTNode(incName, incExpr);

    if (!match(TokenType::RPAREN)) {
        delete init;
        delete cond;
        delete inc;
        return nullptr;
    }

    // 4. Parse loop body block
    ASTNode* body = parseBlock();
    if (body == nullptr) {
        delete init;
        delete cond;
        delete inc;
        return nullptr;
    }

    return new ForStmtASTNode(init, cond, inc, body);
}

ASTNode* Parser::parseIfStatement() {
    if (!match(TokenType::LPAREN)) {
        return nullptr;
    }

    // 1. Parse the conditional expression
    ASTNode* condition = parseExpression();
    if (condition == nullptr) {
        return nullptr;
    }

    if (!match(TokenType::RPAREN)) {
        delete condition;
        return nullptr;
    }

    // 2. Parse the primary "then" block
    ASTNode* thenBody = parseBlock();
    if (thenBody == nullptr) {
        delete condition;
        return nullptr;
    }

    // 3. Handle optional alternative branches recursively
    ASTNode* elseBody = nullptr;
    if (match(TokenType::ELSE)) {
        if (match(TokenType::IF)) {
            // Recursively wrap nested "else if" structures
            elseBody = parseIfStatement();
        } else {
            // Standard fallback "else" block
            elseBody = parseBlock();
        }

        // Error recovery: Cleanup if the else branch failed to parse properly
        if (elseBody == nullptr) {
            delete condition;
            delete thenBody;
            return nullptr;
        }
    }

    return new IfStmtASTNode(condition, thenBody, elseBody);
}

ASTNode* Parser::parseCaseStatement() {
    if (!match(TokenType::LPAREN)) {
        return nullptr;
    }

    // 1. Parse the central matching control expression
    ASTNode* controlExpr = parseExpression();
    if (controlExpr == nullptr) {
        return nullptr;
    }

    if (!match(TokenType::RPAREN)) {
        delete controlExpr;
        return nullptr;
    }

    if (!match(TokenType::LBRACE)) {
        delete controlExpr;
        return nullptr;
    }

    std::vector<std::pair<ASTNode*, ASTNode*>> cases;
    ASTNode* defaultBody = nullptr;
    bool errorOccurred = false;

    // 2. Process all inner matching branches
    while (peek().type != TokenType::RBRACE && peek().type != TokenType::END_OF_FILE) {
        if (match(TokenType::DEFAULT)) {
            if (!match(TokenType::COLON)) {
                errorOccurred = true;
                break;
            }
            
            defaultBody = parseBlock();
            if (defaultBody == nullptr) {
                errorOccurred = true;
                break;
            }
        } else {
            ASTNode* caseKey = parseExpression();
            if (caseKey == nullptr) {
                errorOccurred = true;
                break;
            }

            if (!match(TokenType::COLON)) {
                delete caseKey;
                errorOccurred = true;
                break;
            }

            ASTNode* caseBody = parseBlock();
            if (caseBody == nullptr) {
                delete caseKey;
                errorOccurred = true;
                break;
            }

            cases.push_back({caseKey, caseBody});
        }
    }

    // 3. Error and Verification Boundary Guard
    if (errorOccurred || !match(TokenType::RBRACE)) {
        delete controlExpr;
        if (defaultBody != nullptr) {
            delete defaultBody;
        }
        for (size_t i = 0; i < cases.size(); i++) {
            delete cases[i].first;
            delete cases[i].second;
        }
        return nullptr;
    }

    return new CaseStmtASTNode(controlExpr, cases, defaultBody);
}

ASTNode* Parser::parseReturnStatement() {
    ASTNode* valueExpr = nullptr;

    // 1. If there's an expression before the semicolon, parse it
    if (peek().type != TokenType::SEMICOLON) {
        valueExpr = parseExpression();
        if (valueExpr == nullptr) {
            return nullptr;
        }
    }

    // 2. Consume the trailing semicolon
    if (!match(TokenType::SEMICOLON)) {
        if (valueExpr != nullptr) {
            delete valueExpr;
        }
        return nullptr;
    }

    return new ReturnStmtASTNode(valueExpr);
}

void Parser::synchronize() {
    // Advance once to move past the token that triggered the error phase
    advance();

    while (peek().type != TokenType::END_OF_FILE) {
        // If the token we just passed was a semicolon, we are at a statement boundary
        if (current > 0 && tokens[current - 1].type == TokenType::SEMICOLON) {
            return;
        }

        // Alternatively, look ahead to see if the next token starts a clean statement structure
        switch (peek().type) {
            case TokenType::VAR:
            case TokenType::CONST:
            case TokenType::IF:
            case TokenType::FOR:
            case TokenType::WHILE:
            case TokenType::DO:
            case TokenType::CASE:
            case TokenType::FN:
            case TokenType::RETURN:
                return; // Statement boundary found! Control returns back to the master loop

            default:
                advance(); // Discard the token and keep scanning
                break;
        }
    }
}

ASTNode* Parser::parse() {
    std::vector<ASTNode*> programNodes;

    while (peek().type != TokenType::END_OF_FILE) {
        ASTNode* stmt = parseStatement();
        
        if (stmt != nullptr) {
            programNodes.push_back(stmt);
        } else {
            synchronize(); // Keeps the compiler from dying on a single typo
        }
    }

    return new BlockStmtASTNode(programNodes);
}