#include <bits/stdc++.h>
using namespace std;

class Node {
public:
	string rule, LHS, lexeme, type;
    vector<shared_ptr<Node>> RHS;
    int rhs_size = 0;
};

bool is_terminal(const string &s) {
	return s=="BOF" || s=="EOF" || s=="INT" || s=="NULL" ||
		s=="ID" || s=="NUM" || s=="WAIN" || s=="COMMA" ||
		s=="RETURN" || s=="EQ" || s=="NE" || s=="LT" ||
		s=="LE" || s=="GT" || s=="GE" || s=="LPAREN" || 
		s=="RPAREN" || s=="LBRACE" || s=="RBRACE" || s=="SEMI" || 
		s=="BECOMES" || s=="PLUS" || s=="MINUS" || s=="STAR" ||
		s=="SLASH" || s=="PCT" || s=="IF" || s=="ELSE" ||
		s=="WHILE" || s=="GETCHAR" || s=="PUTCHAR" || s=="PRINTLN" ||
        s == "AMP" || s == "LBRACK" || s == "RBRACK" || s == "DELETE" ||
        s == "NEW" || s == "STAR";
}

shared_ptr<Node> build_parse_tree() {
	string line;
  	if (!getline(cin, line)) return nullptr;
 	istringstream iss(line);
  	vector<string> parts;
	string tok;
	while (iss >> tok) {
		parts.push_back(tok);
	}
	bool has_type = (parts.size() >= 4 && parts[parts.size() - 2] == ":");
  	int effective_tokens = parts.size() - (has_type ? 2 : 0);

	auto node = make_shared<Node>();
	node->rule = line;
	node->LHS = parts[0];
    string myType = has_type ? parts.back() : "";

	if (effective_tokens == 2 && (is_terminal(node->LHS) || parts[1] == ".EMPTY")) {
		node->lexeme = parts[1];
		node->type = myType;
		node->rhs_size = 0;
		return node; // terminal or empty prod
	}
	// nonterminal
	node->lexeme.clear();
	node->type = myType;
	node->rhs_size = effective_tokens - 1;
	for (int i = 0; i < node->rhs_size; i++) {
		node->RHS.emplace_back(build_parse_tree());
	}
  	return node;
}

map<string, map<string, pair<string,int>>> symbol_table;
map<string, pair<string,int>> curr_table;

int ifCount = 0, whileCount = 0, cmpCount = 0, allocCount = 0;

int newIf() { 
	return ++ifCount; 
}

int newWhile() {
	return ++whileCount;
}

int newCmp() { 
	return ++cmpCount; 
}

int newAlloc() {
    return ++allocCount;
}

const string FP  = "$29", SP  = "$30", TMP4= "$4",  TMP5= "$5",  TMP3="$3", TMP6="$6";

static void print_asm(const string &s) {
    cout << s << "\n";
}

static void push_reg(const string &r) {
    print_asm("sw " + r + ", -4(" + SP + ")");
    print_asm("sub " + SP + ", " + SP + ", " + TMP4);
}
static void pop_reg(const string &r) {
    print_asm("add " + SP + ", " + SP + ", " + TMP4);
    print_asm("lw " + r + ", -4(" + SP + ")");
}


void genStart(shared_ptr<Node> n);
void genProcedures(shared_ptr<Node> n);
void genMain(shared_ptr<Node> n);
void genDcls(shared_ptr<Node> n);
void genStatements(shared_ptr<Node> n);
void genStatement(shared_ptr<Node> n);
void genExpr(shared_ptr<Node> n);
void genTerm(shared_ptr<Node> n);
void genFactor(shared_ptr<Node> n);
void genLvalue(shared_ptr<Node> n);
void genTest(shared_ptr<Node> n);
void emitProcedurePrologue(shared_ptr<Node> n);
void emitProcedureEpilogue(shared_ptr<Node> n);

static string procLabel(const string &name) {
    return name == "wain" ? "wain" : "user" + name;
}

// start -> BOF procedures EOF
void genStart(shared_ptr<Node> n) {
    // import print and $4 = 4
    print_asm(".import print");
    print_asm(".import init");
    print_asm(".import delete");
    print_asm(".import new");
    print_asm("lis " + TMP4);
    print_asm(".word 4");
    print_asm("beq $0, $0, wain");
    genProcedures(n->RHS[1]);
}

// procedures -> main
void genProcedures(shared_ptr<Node> n) {
    while (n->LHS == "procedures" && n->rhs_size == 2) {
        auto proc = n->RHS[0];
        // string ret_type = proc->RHS[0]->lexeme;
        string name = proc->RHS[1]->lexeme;
        print_asm(procLabel(name) + ":");
        emitProcedurePrologue(proc);
        genStatements(proc->RHS[7]);
        genExpr(proc->RHS[9]); // return value
        emitProcedureEpilogue(proc);
        n = n->RHS[1];
    }
    if (n->LHS == "procedures" && n->rhs_size == 1) {
        genMain(n->RHS[0]);
    }
}

static void collectParamList(shared_ptr<Node> n, vector<string> &out) {
    if (n->LHS == "params" && n->rhs_size==1) {
        collectParamList(n->RHS[0], out);
    }
    else if (n->LHS == "paramlist" && n->rhs_size==1) {
        out.push_back(n->RHS[0]->RHS[1]->lexeme);
    }
    else if (n->LHS=="paramlist" && n->rhs_size==3) {
        out.push_back(n->RHS[0]->RHS[1]->lexeme);
        collectParamList(n->RHS[2], out);
    }
}

void collectArgList(shared_ptr<Node> n, vector<shared_ptr<Node>>& out) {
    if (n->rhs_size == 1) {
        out.push_back(n->RHS[0]);
    } else {
        out.push_back(n->RHS[0]);
        collectArgList(n->RHS[2], out);
    }
}

void emitProcedurePrologue(shared_ptr<Node> p) {
    curr_table.clear();
    vector<string> params;
    collectParamList(p->RHS[3], params);

    vector<pair<string,string>> locals;
    auto dcls = p->RHS[6];
    while (dcls->rhs_size == 5) {
        string name = dcls->RHS[1]->RHS[1]->lexeme;
        string num  = (dcls->RHS[3]->lexeme == "NULL") ? "1" : dcls->RHS[3]->lexeme;
        locals.emplace_back(name, num);
        dcls = dcls->RHS[0];
    }
    int off = 4 * params.size();
    for (auto &nm : params) {
        curr_table[nm] = { "int", off };
        off -= 4;
    }
    for (auto &pr : locals) {
        curr_table[pr.first] = { "int", off };
        off -= 4;
    }
    push_reg(FP);
    push_reg("$31");
    for (int i = 0; i < (int)params.size(); i++) {
        push_reg("$" + to_string(i+1));
    }
    print_asm("sub " + FP + ", " + SP + ", " + TMP4);
    for (auto &pr : locals) {
        print_asm("lis " + TMP3);
        print_asm(".word " + pr.second);
        push_reg(TMP3);
    }
}

void emitProcedureEpilogue(shared_ptr<Node> /*p*/) {
    int totalSlots = curr_table.size();
    for (int i = 0; i < totalSlots; i++) {
        print_asm("add " + SP + ", " + SP + ", " + TMP4);
    }
    pop_reg("$31");
    pop_reg(FP);
    print_asm("jr $31");
}

// main -> INT WAIN LPAREN dcl COMMA dcl RPAREN LBRACE dcls statements RETURN expr SEMI RBRACE
void genMain(shared_ptr<Node> n) {
    const string proc = "wain";
    curr_table.clear();
    vector<string> params = {n->RHS[3]->RHS[1]->lexeme, n->RHS[5]->RHS[1]->lexeme};
    int off = 4 * params.size();
    for (auto &name : params) {
		curr_table[name] = {"int", off};
		off -= 4;
    }
    auto dcls = n->RHS[8];
    int localOff = 0;
    // dcls -> dcls dcl BECOMES NUM SEMI | .EMPTY
    while (dcls->rhs_size==5) {
      string name = dcls->RHS[1]->RHS[1]->lexeme;
      curr_table[name] = {"int", localOff};
      localOff -= 4;
      dcls = dcls->RHS[0];
    }
    symbol_table[proc] = curr_table;

    print_asm(proc + ":");
    for (int i = 0; i < (int)params.size(); i++) {
		print_asm("sw $" + to_string(i+1) + ", -4(" + SP + ")");
		print_asm("sub " + SP + ", " + SP + ", " + TMP4);
    }
    print_asm("sub " + FP + ", " + SP + ", " + TMP4);

    bool hasArray = (n->RHS[3]->RHS[1]->type == "int*");
    int lbl = newAlloc();
    if (hasArray) {
        print_asm("lw $2, 4(" + FP + ")");
    } else {
        print_asm("lis $2");
        print_asm(".word 0");
    }

    push_reg("$31");
    print_asm("lis " + TMP5);
    print_asm(".word init");
    print_asm("jalr " + TMP5);
    pop_reg("$31");

    dcls = n->RHS[8];
    while (dcls->rhs_size == 5) {
		auto num = dcls->RHS[3]->lexeme=="NULL" ? "1" : dcls->RHS[3]->lexeme;
		print_asm("lis " + TMP3);
		print_asm(".word " + num);
		print_asm("sw " + TMP3 + ", -4(" + SP + ")");
		print_asm("sub " + SP + ", " + SP + ", " + TMP4);
		dcls = dcls->RHS[0];
    }

    genStatements(n->RHS[9]);
    genExpr(n->RHS[11]); // val -> $3

    int total = params.size() + ((int)curr_table.size() - (int)params.size());
    for (int i = 0; i < total; i++) {
      	print_asm("add " + SP + ", " + SP + ", " + TMP4);
	}
    print_asm("jr $31");
}

// dcls -> dcls dcl BECOMES NUM SEMI | .EMPTY
void genDcls(shared_ptr<Node> n) {
}

// statements -> statements statement | .EMPTY
void genStatements(shared_ptr<Node> n) {
    if (n->rhs_size == 2) {
		genStatements(n->RHS[0]);
		genStatement (n->RHS[1]);
    }
}

// statement ->
//    lvalue BECOMES expr SEMI
//  | IF LPAREN test RPAREN LBRACE statements RBRACE ELSE LBRACE statements RBRACE
//  | WHILE LPAREN test RPAREN LBRACE statements RBRACE
//  | PUTCHAR LPAREN expr RPAREN SEMI
//  | PRINTLN LPAREN expr RPAREN SEMI
void genStatement(shared_ptr<Node> n) {
  	auto lhs = n->RHS[0]->LHS;
	if (lhs == "lvalue") {
		push_reg("$5");
		genExpr(n->RHS[2]);
		push_reg("$3");
		genLvalue(n->RHS[0]);
		pop_reg ("$5");
		print_asm("sw $5, 0($3)");
		pop_reg("$5");
		return;
	}
	else if (lhs == "IF") {
		int id = newIf();
		genTest(n->RHS[2]);
		print_asm("beq $3, $0, else" + to_string(id));
		genStatements(n->RHS[5]);
		print_asm("beq $0, $0, endif" + to_string(id));
		print_asm("else" + to_string(id) + ":");
		genStatements(n->RHS[9]);
		print_asm("endif" + to_string(id) + ":");
	}
	else if (lhs == "WHILE") {
		int id = newWhile();
		print_asm("while" + to_string(id) + ":");
		genTest(n->RHS[2]);
		print_asm("beq $3, $0, endwhile" + to_string(id));
		genStatements(n->RHS[5]);
		print_asm("beq $0, $0, while" + to_string(id));
		print_asm("endwhile" + to_string(id) + ":");
	}
	else if (lhs == "PUTCHAR") {
		genExpr(n->RHS[2]);
		print_asm("lis " + TMP5);
		print_asm(".word 0xffff000c");
		print_asm("sw $3, 0(" + TMP5 + ")");
	}
	else if (lhs == "PRINTLN") {
		push_reg("$31");
		genExpr(n->RHS[2]);
		print_asm("add $1, $3, $0");
		print_asm("lis " + TMP5);
		print_asm(".word print");
		print_asm("jalr " + TMP5);
		pop_reg ("$31");
    } else if (lhs == "DELETE") {
        int lbl = newAlloc();
        genExpr(n->RHS[3]);
        print_asm("lis " + TMP5);
        print_asm(".word 1");
        print_asm("beq $3, $5, deldone" + to_string(lbl));
        print_asm("add $1, $3, $0");
        push_reg("$31");
        print_asm("lis " + TMP5);
        print_asm(".word delete");
        print_asm("jalr " + TMP5);
        pop_reg("$31");
        print_asm("deldone" + to_string(lbl) + ":");
        return;
    }
}

// test -> expr (EQ | NE | LT | LE | GT | GE) expr
void genTest(shared_ptr<Node> n) {
    genExpr(n->RHS[0]);
    push_reg("$3");
    genExpr(n->RHS[2]);
    pop_reg ("$5");
    string op = n->RHS[1]->lexeme;
    int lbl = newCmp();
    bool leftPtr = (n->RHS[0]->type == "int*");
    bool rightPtr = (n->RHS[2]->type == "int*");
    if (leftPtr && rightPtr) {
        if (op == "<") {
            print_asm("sltu $3, $5, $3");
        }
        else if (op == ">") {
            print_asm("sltu $3, $3, $5");
        } else if (op == "<=") {
            print_asm("sltu $3, $3, $5");
            print_asm("beq  $3, $0, setle" + to_string(lbl));
            // right < left == 1
            print_asm("lis $3");
            print_asm(".word 0");
            print_asm("beq $0, $0, endle" + to_string(lbl));
            // right <= left == 0
            print_asm("setle" + to_string(lbl) + ":");
            print_asm("lis $3");  print_asm(".word 1");
            print_asm("endle" + to_string(lbl) + ":");
        } else if (op == ">=") {
            print_asm("sltu $3, $5, $3");
            print_asm("beq  $3, $0, setge" + to_string(lbl));
            // right < left == 1
            print_asm("lis $3");
            print_asm(".word 0");
            print_asm("beq $0, $0, endge" + to_string(lbl));
            // right <= left == 0
            print_asm("setge" + to_string(lbl) + ":");
            print_asm("lis $3");  print_asm(".word 1");
            print_asm("endge" + to_string(lbl) + ":");
        } else if (op == "==") {
            print_asm("beq $5, $3, seteq" + to_string(lbl));
            // false
            print_asm("lis $3");
            print_asm(".word 0");
            print_asm("beq $0, $0, endeq" + to_string(lbl));
            // true
            print_asm("seteq" + to_string(lbl) + ":");
            print_asm("lis $3");
            print_asm(".word 1");
            print_asm("endeq" + to_string(lbl) + ":");
        } else if (op == "!=") {
            print_asm("bne $5, $3, setne" + to_string(lbl));
            // equal
            print_asm("lis $3");
            print_asm(".word 0");
            print_asm("beq $0, $0, endne" + to_string(lbl));
            // not equal
            print_asm("setne" + to_string(lbl) + ":");
            print_asm("lis $3");
            print_asm(".word 1");
            print_asm("endne" + to_string(lbl) + ":");
        }
    } else {
        if (op == "<") {
            print_asm("slt $3, $5, $3");
        }
        else if (op == ">") {
            print_asm("slt $3, $3, $5");
        }
        else if (op == "<=") {
            print_asm("slt $3, $3, $5");
            print_asm("beq  $3, $0, setle" + to_string(lbl));
            // right < left == 1
            print_asm("lis $3");
            print_asm(".word 0");
            print_asm("beq $0, $0, endle" + to_string(lbl));
            // right <= left == 0
            print_asm("setle" + to_string(lbl) + ":");
            print_asm("lis $3");  print_asm(".word 1");
            print_asm("endle" + to_string(lbl) + ":");
        }
        else if (op == ">=") {
            print_asm("slt $3, $5, $3");
            print_asm("beq  $3, $0, setge" + to_string(lbl));
            // right < left == 1
            print_asm("lis $3");
            print_asm(".word 0");
            print_asm("beq $0, $0, endge" + to_string(lbl));
            // right <= left == 0
            print_asm("setge" + to_string(lbl) + ":");
            print_asm("lis $3");  print_asm(".word 1");
            print_asm("endge" + to_string(lbl) + ":");
        }
        else if (op == "==") {
            print_asm("beq $5, $3, seteq" + to_string(lbl));
            // false
            print_asm("lis $3");
            print_asm(".word 0");
            print_asm("beq $0, $0, endeq" + to_string(lbl));
            // true
            print_asm("seteq" + to_string(lbl) + ":");
            print_asm("lis $3");
            print_asm(".word 1");
            print_asm("endeq" + to_string(lbl) + ":");
        }
        else if (op == "!=") {
            print_asm("bne $5, $3, setne" + to_string(lbl));
            // equal
            print_asm("lis $3");
            print_asm(".word 0");
            print_asm("beq $0, $0, endne" + to_string(lbl));
            // not equal
            print_asm("setne" + to_string(lbl) + ":");
            print_asm("lis $3");
            print_asm(".word 1");
            print_asm("endne" + to_string(lbl) + ":");
        }
    }
}

// expr -> term
//      | expr PLUS term
//      | expr MINUS term
void genExpr(shared_ptr<Node> n) {
	if (n->rhs_size == 1) {
		genTerm(n->RHS[0]);
	} else {
		genExpr(n->RHS[0]);
		push_reg("$3");
		genTerm(n->RHS[2]);
		pop_reg("$5");
        bool leftPtr  = (n->RHS[0]->type == "int*");
        bool rightPtr = (n->RHS[2]->type == "int*");
		if (n->RHS[1]->lexeme == "+") {
            if (leftPtr && !rightPtr) {
                // pointer + int
                print_asm("mult $3, " + TMP4);
                print_asm("mflo $3");
                print_asm("add $3, $5, $3");
            } else if (!leftPtr && rightPtr) {
                // int + pointer
                print_asm("mult $5, " + TMP4);
                print_asm("mflo $5");
                print_asm("add $3, $5, $3");
            } else {
                // int + int
                print_asm("add $3, $5, $3");
            }
        } else {
            if (leftPtr && !rightPtr) {
                // pointer - int
                print_asm("mult $3, " + TMP4);
                print_asm("mflo $3");
                print_asm("sub  $3, $5, $3");
            } else if (leftPtr && rightPtr) {
                print_asm("sub $3, $5, $3");
                print_asm("div $3, " + TMP4);
                print_asm("mflo $3");
            } else {
                print_asm("sub $3, $5, $3");
            }
        }
	}
}

// term -> factor
//      | term STAR factor
//      | term SLASH factor
//      | term PCT factor
void genTerm(shared_ptr<Node> n) {
	if (n->rhs_size == 1) {
		genFactor(n->RHS[0]);
	} else {
		genTerm(n->RHS[0]);
		push_reg("$3");
		genFactor(n->RHS[2]);
		pop_reg("$5");
		string op = n->RHS[1]->lexeme;
		if (op=="*") {
			print_asm("mult $5, $3"); 
			print_asm("mflo $3");
		} else if (op=="/") {
			print_asm("div  $5, $3"); 
			print_asm("mflo $3");
		} else {
			print_asm("div  $5, $3"); 
			print_asm("mfhi $3");
		}
	}
}

// factor -> NUM
//        | ID
//        | LPAREN expr RPAREN
//        | LPAREN lvalue RPAREN
//        | GETCHAR LPAREN RPAREN
void genFactor(shared_ptr<Node> n) {
    if (n->rhs_size == 5 && n->LHS == "factor" && n->RHS[0]->LHS == "NEW") {
        int lbl = newAlloc();
        genExpr(n->RHS[3]);
        print_asm("add $1, $3, $0");
        push_reg("$31");
        print_asm("lis " + TMP5);
        print_asm(".word new");
        print_asm("jalr " + TMP5);
        pop_reg("$31");
        print_asm("beq $3, $0, allocfail" + to_string(lbl));
        print_asm("beq $0, $0, allocdone" + to_string(lbl));
        print_asm("allocfail" + to_string(lbl) + ":");
        print_asm("lis $3"); print_asm(".word 1");
        print_asm("allocdone" + to_string(lbl) + ":");
        return;
    }
    if (n->rhs_size == 1 && n->RHS[0]->LHS == "NULL") {
        print_asm("lis $3");
        print_asm(".word 1");
        return;
    } else if (n->rhs_size == 2 && n->RHS[0]->LHS == "AMP") {
        genLvalue(n->RHS[1]);
        return;
    } else if (n->rhs_size==2 && n->RHS[0]->LHS=="STAR") {
        genFactor(n->RHS[1]);
        print_asm("lw $3, 0($3)");
        return;
    } else if (n->rhs_size == 1 && n->RHS[0]->LHS=="NUM") {
		print_asm("lis $3");
		print_asm(".word " + n->RHS[0]->lexeme);
	} else if (n->rhs_size == 1 && n->RHS[0]->LHS == "ID") {
		auto [type, offset] = curr_table[n->RHS[0]->lexeme];
		print_asm("lw $3, " + to_string(offset) + "(" + FP + ")");
	} else if (n->rhs_size == 3 && n->RHS[0]->LHS == "GETCHAR") {
		print_asm("lis $3");
		print_asm(".word 0xffff0004");
		print_asm("lw $3, 0($3)");
	} else if (n->rhs_size == 3 && n->RHS[0]->LHS == "ID" && n->RHS[1]->LHS == "LPAREN" && n->RHS[2]->LHS == "RPAREN") {
        string fn = n->RHS[0]->lexeme;
        push_reg("$31");
        print_asm("lis " + TMP5);
        print_asm(".word " + procLabel(fn));
        print_asm("jalr " + TMP5);
        pop_reg("$31");
        return;
    } else if (n->rhs_size == 4 && n->RHS[0]->LHS == "ID" && n->RHS[1]->LHS == "LPAREN" && n->RHS[3]->LHS == "RPAREN") {
        string fn = n->RHS[0]->lexeme;
        vector<shared_ptr<Node>> args;
        collectArgList(n->RHS[2], args);
        for (auto &arg : args) {
            genExpr(arg); 
            push_reg("$3");
        }
        for (int i = (int)args.size(); i >= 1; --i) {
            pop_reg("$"+to_string(i));
        }
        push_reg("$31");
        print_asm("lis " + TMP5);
        print_asm(".word " + procLabel(fn));
        print_asm("jalr " + TMP5);
        pop_reg("$31");
        return;
    } 
    if (n->rhs_size == 3 && n->RHS[0]->LHS == "LPAREN") {
		genExpr(n->RHS[1]);
        return;
    }
}

// lvalue -> ID
//        | STAR factor
//        | LPAREN lvalue RPAREN
void genLvalue(shared_ptr<Node> n) {
    if (n->rhs_size==2 && n->RHS[0]->LHS=="STAR") {
		genFactor(n->RHS[1]);
        return;
    }
	if (n->rhs_size == 1 && n->RHS[0]->LHS == "ID") {
		string name = n->RHS[0]->lexeme;
		int offset = curr_table[name].second;
		print_asm("lis $3");
		print_asm(".word " + to_string(offset));
		print_asm("add $3, $3, " + FP);
	} else if (n->rhs_size==3 && n->RHS[0]->LHS=="LPAREN") {
        genLvalue(n->RHS[1]);
    } else {
		genLvalue(n->RHS[1]);
	}
}

int main(){
	auto root = build_parse_tree();
	genStart(root);
	return 0;
}
