#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "Errors.hpp"
#include "Library.hpp"

int main() {
    Library library;

    std::string line;
    while (std::getline(std::cin, line)) {
        if (line.empty()) continue;

        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "quit") break;

        try {
            if (cmd == "add") {
                std::string type;
                if (!(iss >> type)) throw ArgumentError("invalid arguments for add");
                if (type == "user") {
                    std::string id, name;
                    if (!(iss >> id >> name)) throw ArgumentError("invalid arguments for add user");
                    library.addUser(id, name);
                } else {
                    std::string id, title, author;
                    if (!(iss >> id >> title >> author))
                        throw ArgumentError("invalid arguments for add " + type);
                    if (type == "ebook") library.addEBook(id, title, author);
                    else library.addBook(type, id, title, author);
                }
            } else if (cmd == "take") {
                std::string bookId, userId;
                if (!(iss >> bookId >> userId)) throw ArgumentError("invalid arguments for take");
                library.take(bookId, userId);
            } else if (cmd == "put") {
                std::string bookId, userId;
                if (!(iss >> bookId >> userId)) throw ArgumentError("invalid arguments for put");
                library.put(bookId, userId);
            } else if (cmd == "check") {
                std::string userId;
                if (!(iss >> userId)) throw ArgumentError("invalid arguments for check");
                for (const auto& l : library.check(userId)) std::cout << l << "\n";
            } else if (cmd == "ban") {
                std::string userId;
                if (!(iss >> userId)) throw ArgumentError("invalid arguments for ban");
                library.ban(userId);
            } else if (cmd == "unban") {
                std::string userId;
                if (!(iss >> userId)) throw ArgumentError("invalid arguments for unban");
                library.unban(userId);
            } else if (cmd == "renew") {
                std::string userId;
                if (!(iss >> userId)) throw ArgumentError("invalid arguments for renew");
                library.renew(userId);
            } else if (cmd == "list") {
                for (const auto* item : library.list()) std::cout << *item << "\n";
            } else if (cmd == "find") {
                std::string q;
                if (!(iss >> q)) throw ArgumentError("invalid arguments for find");
                for (const auto* item : library.search(q)) std::cout << *item << "\n";
            } else if (cmd == "overdue") {
                for (const auto& l : library.overdue()) std::cout << l << "\n";
            } else if (cmd == "report") {
                for (const auto& l : library.report()) std::cout << l << "\n";
            } else if (cmd == "tick") {
                int n = 1;
                std::string token;
                if (iss >> token) {
                    std::istringstream ts(token);
                    if (!(ts >> n)) throw ArgumentError("invalid arguments for tick");
                }
                std::cout << "day " << library.tick(n) << "\n";
            } else if (cmd == "remove") {
                std::string id;
                if (!(iss >> id)) throw ArgumentError("invalid arguments for remove");
                library.remove(id);
            } else {
                throw ArgumentError("unknown command: " + cmd);
            }
        } catch (const LibraryError& e) {
            std::cout << "error: " << e.what() << "\n";
        } catch (const std::exception& e) {
            std::cout << "error: " << e.what() << "\n";
        }
    }
    return 0;
}
