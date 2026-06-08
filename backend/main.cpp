// Simple single-threaded HTTP todo list server in portable C++
#include <bits/stdc++.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif

using namespace std;

#ifdef _WIN32
using sock_t = SOCKET;
#else
using sock_t = int;
#endif

static const int PORT = 8080;
static const string DATA_FILE = "todos.db";

struct Todo { int id; string text; bool done; };

vector<Todo> todos;
int nextId = 1;

string escape_json(const string &s){
    string out;
    for(char c: s){
        switch(c){
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default: out += c; break;
        }
    }
    return out;
}

void load_data(){
    todos.clear();
    ifstream in(DATA_FILE);
    if(!in) return;
    string line;
    while(getline(in,line)){
        if(line.empty()) continue;
        int id=0; int done=0; string text;
        size_t p1 = line.find('\t');
        if(p1==string::npos) continue;
        size_t p2 = line.find('\t', p1+1);
        if(p2==string::npos) continue;
        id = stoi(line.substr(0,p1));
        done = stoi(line.substr(p1+1,p2-p1-1));
        text = line.substr(p2+1);
        todos.push_back({id,text,done!=0});
        nextId = max(nextId, id+1);
    }
}

void save_data(){
    ofstream out(DATA_FILE, ios::trunc);
    for(auto &t: todos){
        out << t.id << '\t' << (t.done?1:0) << '\t' << t.text << "\n";
    }
}

string build_json_list(){
    string s = "[";
    bool first=true;
    for(auto &t: todos){
        if(!first) s += ",";
        first = false;
        s += "{\"id\":" + to_string(t.id)
             + ",\"text\":\"" + escape_json(t.text) + "\""
             + ",\"done\":" + (t.done?"true":"false") + "}";
    }
    s += "]";
    return s;
}

string http_response(const string &status, const string &body, const string &ctype = "application/json"){
    string hdr = "HTTP/1.1 " + status + "\r\n";
    hdr += "Content-Type: " + ctype + "; charset=utf-8\r\n";
    hdr += "Content-Length: " + to_string(body.size()) + "\r\n";
    hdr += "Access-Control-Allow-Origin: *\r\n";
    hdr += "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n";
    hdr += "Access-Control-Allow-Headers: Content-Type\r\n";
    hdr += "Connection: close\r\n\r\n";
    return hdr + body;
}

string trim(const string &s){
    size_t a=0,b=s.size();
    while(a<b && isspace((unsigned char)s[a])) ++a;
    while(b>a && isspace((unsigned char)s[b-1])) --b;
    return s.substr(a,b-a);
}

string get_header_value(const vector<pair<string,string>>&headers, const string &key){
    for(auto &h: headers){
        string k=h.first;
        for(auto &c:k) c = tolower((unsigned char)c);
        if(k==key) return h.second;
    }
    return "";
}

void handle_client(sock_t client){
    string buf;
    char tmp[4096];
    int r;
#ifdef _WIN32
    r = recv(client, tmp, sizeof(tmp), 0);
#else
    r = (int)recv(client, tmp, sizeof(tmp), 0);
#endif
    if(r<=0) return;
    buf.append(tmp, tmp+r);
    while(buf.find("\r\n\r\n")==string::npos){
#ifdef _WIN32
        r = recv(client, tmp, sizeof(tmp), 0);
#else
        r = (int)recv(client, tmp, sizeof(tmp), 0);
#endif
        if(r<=0) break;
        buf.append(tmp, tmp+r);
    }
    size_t hdr_end = buf.find("\r\n\r\n");
    if(hdr_end==string::npos) return;
    string hdrs = buf.substr(0,hdr_end);
    string body = buf.substr(hdr_end+4);

    istringstream sin(hdrs);
    string request_line;
    getline(sin, request_line);
    request_line = trim(request_line);
    vector<pair<string,string>> headers;
    string line;
    while(getline(sin,line)){
        if(line.empty()) continue;
        size_t p = line.find(':');
        if(p==string::npos) continue;
        string k = line.substr(0,p);
        string v = trim(line.substr(p+1));
        for(auto &c:k) c = tolower((unsigned char)c);
        headers.push_back({k,v});
    }
    string method, path, proto;
    {
        istringstream rs(request_line);
        rs >> method >> path >> proto;
    }

    string cl = get_header_value(headers, "content-length");
    int content_length = cl.empty()?0:stoi(cl);
    while((int)body.size() < content_length){
#ifdef _WIN32
        r = recv(client, tmp, sizeof(tmp), 0);
#else
        r = (int)recv(client, tmp, sizeof(tmp), 0);
#endif
        if(r<=0) break;
        body.append(tmp, tmp+r);
    }

    if(method=="OPTIONS"){
        string out = "HTTP/1.1 204 No Content\r\nAccess-Control-Allow-Origin: *\r\nAccess-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\nAccess-Control-Allow-Headers: Content-Type\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
#ifdef _WIN32
        send(client, out.c_str(), (int)out.size(), 0);
        closesocket(client);
#else
        send(client, out.c_str(), out.size(), 0);
        close(client);
#endif
        return;
    }

    if(method=="GET" && path=="/todos"){
        string body = build_json_list();
        string out = http_response("200 OK", body);
#ifdef _WIN32
        send(client, out.c_str(), (int)out.size(), 0);
        closesocket(client);
#else
        send(client, out.c_str(), out.size(), 0);
        close(client);
#endif
        return;
    }

    if(method=="POST" && path=="/todos"){
        string txt;
        size_t p = body.find("\"text\"");
        if(p!=string::npos){
            size_t q = body.find(':', p);
            if(q!=string::npos){
                size_t s = body.find('"', q);
                if(s!=string::npos){
                    size_t e = body.find('"', s+1);
                    if(e!=string::npos) txt = body.substr(s+1, e-s-1);
                }
            }
        }
        if(txt.empty()) txt = "";
        Todo t{nextId++, txt, false};
        todos.push_back(t);
        save_data();
        string item = "{\"id\":" + to_string(t.id) + ",\"text\":\"" + escape_json(t.text) + "\",\"done\":false}";
        string out = http_response("201 Created", item);
#ifdef _WIN32
        send(client, out.c_str(), (int)out.size(), 0);
        closesocket(client);
#else
        send(client, out.c_str(), out.size(), 0);
        close(client);
#endif
        return;
    }

    if((method=="PUT" || method=="DELETE") && path.rfind("/todos/",0)==0){
        string idstr = path.substr(7);
        int id = stoi(idstr);
        auto it = find_if(todos.begin(), todos.end(), [&](const Todo &a){ return a.id==id; });
        if(it==todos.end()){
            string out = http_response("404 Not Found", "{\"error\":\"not found\"}");
#ifdef _WIN32
            send(client, out.c_str(), (int)out.size(), 0);
            closesocket(client);
#else
            send(client, out.c_str(), out.size(), 0);
            close(client);
#endif
            return;
        }
        if(method=="DELETE"){
            todos.erase(it);
            save_data();
            string out = http_response("200 OK", "{\"ok\":true}");
#ifdef _WIN32
            send(client, out.c_str(), (int)out.size(), 0);
            closesocket(client);
#else
            send(client, out.c_str(), out.size(), 0);
            close(client);
#endif
            return;
        }
        string newtext=""; bool hasText=false; bool hasDone=false; bool doneVal=false;
        size_t p1 = body.find("\"text\"");
        if(p1!=string::npos){
            size_t q = body.find('"', body.find(':',p1));
            if(q!=string::npos){
                size_t e = body.find('"', q+1);
                if(e!=string::npos){ newtext = body.substr(q+1,e-q-1); hasText=true; }
            }
        }
        size_t p2 = body.find("\"done\"");
        if(p2!=string::npos){
            size_t q = body.find(':', p2);
            if(q!=string::npos){
                size_t s = q+1;
                while(s<body.size() && isspace((unsigned char)body[s])) s++;
                if(body.compare(s,4,"true")==0){ hasDone=true; doneVal=true; }
                else if(body.compare(s,5,"false")==0){ hasDone=true; doneVal=false; }
            }
        }
        if(hasText) it->text = newtext;
        if(hasDone) it->done = doneVal;
        save_data();
        string item = "{\"id\":" + to_string(it->id) + ",\"text\":\"" + escape_json(it->text) + "\",\"done\":" + (it->done?"true":"false") + "}";
        string out = http_response("200 OK", item);
#ifdef _WIN32
        send(client, out.c_str(), (int)out.size(), 0);
        closesocket(client);
#else
        send(client, out.c_str(), out.size(), 0);
        close(client);
#endif
        return;
    }

    string out = http_response("404 Not Found", "{\"error\":\"not found\"}");
#ifdef _WIN32
    send(client, out.c_str(), (int)out.size(), 0);
    closesocket(client);
#else
    send(client, out.c_str(), out.size(), 0);
    close(client);
#endif
}

int main(){
#ifdef _WIN32
    WSADATA wsaData;
    if(WSAStartup(MAKEWORD(2,2), &wsaData)!=0){
        cerr << "WSAStartup failed\n";
        return 1;
    }
#endif
    load_data();
    sock_t server_fd;
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(server_fd < 0){ cerr << "socket() failed\n"; return 1; }
    int opt = 1;
#ifdef _WIN32
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
#else
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);
    if(bind(server_fd, (sockaddr*)&addr, sizeof(addr))<0){ cerr << "bind() failed\n"; return 1; }
    if(listen(server_fd, 10)<0){ cerr << "listen() failed\n"; return 1; }
    cout << "Todo backend listening on port " << PORT << "\n";
    while(true){
        sockaddr_in cli; socklen_t clilen = sizeof(cli);
        sock_t client = accept(server_fd, (sockaddr*)&cli, &clilen);
        if(client<0) continue;
        handle_client(client);
    }
#ifdef _WIN32
    closesocket(server_fd);
    WSACleanup();
#else
    close(server_fd);
#endif
    return 0;
}
