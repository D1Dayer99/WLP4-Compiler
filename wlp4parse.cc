#include <iostream>
#include <vector>
#include <string>
#include <deque>
#include <sstream>
#include <map>
#include <memory>
#include <algorithm>
#include "wlp4data.h"
using namespace std;

struct Node {
    string value;
    vector<shared_ptr<Node>> children;
    Node(const string &val) : value(val) {}
};

// preorder traversal to print the parse tree
static void preorder(const shared_ptr<Node> &n) {
    cout << n->value << "\n";
    for (auto &c : n->children)
        preorder(c);
}

int main() {
    istringstream in(WLP4_COMBINED);
    string header, line;

    vector<pair<string, vector<string>>> rules;

    if (!getline(in, header) || header != ".CFG") {
        cerr << "Expected .CFG\n";
        return 1;
    }

    // CFG rules
    while (getline(in, line)) {
        if (!line.empty() && line[0] == '.') {
            header = line;
            break;
        }
        istringstream iss(line);
        string lhs;
        iss >> lhs;
        vector<string> rhs;
        string symbol;
        while (iss >> symbol) {
            rhs.push_back(symbol);
        }
        rules.emplace_back(lhs, rhs);
    }

    // Transitions
    map <int, map<string, int>> transitions;
    if (header != ".TRANSITIONS") {
        cerr << "Expected .TRANSITIONS\n";
        return 1;
    }

    while (getline(in, line)) {
        if (!line.empty() && line[0] == '.') {
            header = line;
            break;
        }
        istringstream iss(line);
        int from, to;
        string symbol;
        iss >> from >> symbol >> to;
        transitions[from][symbol] = to;
    }

    // Reductions
    map<int, map<string, int>> reductions;
    map<int, int> accept_rule;
    if (header != ".REDUCTIONS") {
        cerr << "Expected .REDUCTIONS\n";
        return 1;
    }

    while (getline(in, line)) {
        if (line == ".END") {
            break;
        }
        istringstream iss(line);
        int state, rule_num;
        string tag;
        iss >> state >> rule_num >> tag;
        if (tag == ".ACCEPT") {
            accept_rule[state] = rule_num;
        } else {
            reductions[state][tag] = rule_num;
        }
    }

    // (kind, lexeme)
    deque<pair<string, string>> tokens;
    string kind, lex;
    while (cin >> kind >> lex) {
        tokens.emplace_back(kind, lex);
    }

    // BOF, EOF
    tokens.emplace_front("BOF", "BOF");
    tokens.emplace_back("EOF", "EOF");

    // states and corresponding nodes in parse tree
    vector<int> state_stack = {0};
    vector<shared_ptr<Node>> node_stack;
    int shift_count = 0;

    // SLR
    while (true) {
        int current_state = state_stack.back();

        // Accept
        if (tokens.empty() && accept_rule.count(current_state)) {
            int rule_num = accept_rule[current_state];
            auto &rule = rules[rule_num];
            // Pop RHS
            vector<shared_ptr<Node>> children;
            for (auto &symbol : rule.second) {
                if (symbol == ".EMPTY") continue;
                state_stack.pop_back();
                children.push_back(node_stack.back());
                node_stack.pop_back();
            }
            reverse(children.begin(), children.end()); // restore left-to-right order

            // build root with full production
            string lhs = rule.first;
            for (auto &s : rule.second) {
                lhs += " " + s;
            }
            auto root = make_shared<Node>(lhs);
            root->children = move(children);
            preorder(root);
            return 0;
        }

        // lookahead token
        const string &look = tokens.front().first;

        // Reduction
        if (reductions[current_state].count(look)) {
            int rule_num = reductions[current_state][look];
            const auto &rule = rules[rule_num];
            vector<shared_ptr<Node>> children;

            // Pop RHS
            for (auto &symbol : rule.second) {
                if (symbol == ".EMPTY") continue;
                state_stack.pop_back();
                children.push_back(node_stack.back());
                node_stack.pop_back();
            }
            reverse(children.begin(), children.end());

            // nonterminal node for lhs
            string lhs = rule.first;
            for (const auto &s : rule.second) {
                lhs += " " + s;
            }
            auto node = make_shared<Node>(lhs);
            node->children = move(children);

            // find next state after reduction
            int prev = state_stack.back();
            auto it = transitions[prev].find(rule.first);
            if (it == transitions[prev].end()) {
                cerr << "ERROR at " << (shift_count+1) << "\n";
                return 1;
            }
            state_stack.push_back(it->second);
            node_stack.push_back(node);
            continue;
        }
        // Shift
        if (transitions[current_state].count(look)) {
            auto tk = tokens.front(); 
            tokens.pop_front();
            if (tk.first != "BOF" && tk.first != "EOF")
                ++shift_count;
            auto leaf = make_shared<Node>(tk.first + " " + tk.second);
            node_stack.push_back(leaf);
            state_stack.push_back(transitions[current_state][tk.first]);
            continue;
        }

        // Error
        cerr << "ERROR at " << (shift_count+1) << '\n';
        return 1;
    }
}

