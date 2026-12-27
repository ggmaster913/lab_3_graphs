#include "application.h"

#include <cerrno>
#include <charconv>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace {
using namespace lab;

void help() {
    std::cout << R"(Вершины задаются буквами A…Z или номерами с 0. Дроби вводите через точку.
  пример                         загрузить сеть A–B–C и изолированную D
  новый V                        создать V изолированных вершин
  добавить A B 2                 добавить ребро с весом 2
  вес A B 0.5                    изменить вес
  удалить A B                    убрать ребро
  ген цепь V seed min max        также звезда или полный
  ген случайный V E seed min max задать точное число рёбер
  граф                           показать все вершины и рёбра
  путь д A C                     Дейкстра от A до всех, маршрут к C
  путь б A D                     Беллман — Форд, с шагами при V ≤ 12
  компоненты                     показать разбиение и ход обхода
  проверка A                     проверить оба поиска и компоненты (без A при V = 0)
  замер A 9                      сравнить поиски и отдельно измерить BFS (1–101 повтор)
  csv файл.csv                   сохранить последний замер
  помощь                         список команд
  выход                          завершить работу
)";
}

std::string word(std::istream& in) {
    std::string text;
    if (!(in >> text)) throw std::invalid_argument("Недостаточно параметров. Введите «помощь»");
    return text;
}

void finish(std::istream& in) {
    std::string extra;
    if (in >> extra) throw std::invalid_argument("Лишний параметр «" + extra + "»");
}

template<class T>
T integer(const std::string& text) {
    T value{};
    const char* end = text.data() + text.size();
    const std::from_chars_result parsed = std::from_chars(text.data(), end, value);
    if (parsed.ec != std::errc{} || parsed.ptr != end)
        throw std::invalid_argument("Неверное целое число «" + text + "»");
    return value;
}

int vertex(std::istream& in) {
    const std::string token = word(in);
    if (token.size() == 1) {
        if (token[0] >= 'A' && token[0] <= 'Z') return token[0] - 'A';
        if (token[0] >= 'a' && token[0] <= 'z') return token[0] - 'a';
    }
    return integer<int>(token);
}

double weight(std::istream& in) {
    const std::string text = word(in);
    char* end = nullptr;
    errno = 0;
    const double value = std::strtod(text.c_str(), &end);
    if (end != text.c_str() + text.size() || (errno == ERANGE && value == 0))
        throw std::invalid_argument("Неверный вес «" + text + "»");
    return value;
}

Generation<double> settings(std::istream& in) {
    const std::string kind = word(in);
    Generation<double> spec{};
    if (kind == "цепь") spec.topology = Topology::Chain;
    else if (kind == "звезда") spec.topology = Topology::Star;
    else if (kind == "полный") spec.topology = Topology::Complete;
    else if (kind == "случайный") spec.topology = Topology::Random;
    else throw std::invalid_argument("Нет такой топологии");
    spec.vertices = integer<int>(word(in));
    spec.edges = spec.topology == Topology::Random ? integer<int>(word(in)) : -1;
    spec.seed = integer<unsigned>(word(in));
    spec.low = weight(in);
    spec.high = weight(in);
    finish(in);
    return spec;
}

void edit(Graph<double>& graph, const std::string& command, std::istream& in) {
    if (command == "пример") {
        finish(in);
        graph = exampleGraph();
    } else if (command == "новый") {
        const int n = integer<int>(word(in));
        finish(in);
        graph = Graph<double>(n);
    } else if (command == "ген") {
        graph = generate(settings(in));
    } else {
        const int u = vertex(in);
        const int v = vertex(in);
        const double w = command == "удалить" ? 0 : weight(in);
        finish(in);
        if (command == "добавить") graph.addEdge(u, v, w);
        else if (command == "вес") graph.setWeight(u, v, w);
        else graph.removeEdge(u, v);
    }
}

void search(const Graph<double>& graph, std::istream& in, Trace<double>* trace) {
    const std::string mode = word(in);
    Algorithm algorithm;
    if (mode == "д") algorithm = Algorithm::Dijkstra;
    else if (mode == "б") algorithm = Algorithm::BellmanFord;
    else throw std::invalid_argument("Укажите «д» или «б»");
    const int source = vertex(in);
    const int target = vertex(in);
    finish(in);
    graph.checkVertex(target);
    const Paths<double> result = shortestPaths(graph, source, algorithm, trace);
    if (trace) std::cout << describeTrace(*trace);
    std::cout << describePaths(result, target);
}

class Console {
    Graph<double> graph = exampleGraph();
    Timing timing{};

public:
    bool execute(const std::string& line) {
        std::istringstream in(line);
        std::string command;
        if (!(in >> command)) return true;
        Trace<double> steps;
        Trace<double>* trace = graph.size() <= 12 ? &steps : nullptr;

        if (command == "выход") {
            finish(in);
            return false;
        } else if (command == "помощь") {
            finish(in);
            help();
        } else if (command == "пример" || command == "новый" || command == "ген" ||
                   command == "добавить" || command == "вес" || command == "удалить") {
            edit(graph, command, in);
            timing = {}; // Сбрасываем замер только после успешной правки.
            if (graph.size() <= 12) std::cout << describeGraph(graph);
            else std::cout << "Граф обновлён. V = " << graph.size() << ", E = " << graph.edgeCount()
                           << ". Введите «граф» для просмотра.\n";
        } else if (command == "граф") {
            finish(in);
            std::cout << describeGraph(graph);
        } else if (command == "путь") {
            search(graph, in, trace);
        } else if (command == "компоненты") {
            finish(in);
            const Components parts = components(graph, trace);
            if (trace) std::cout << describeTrace(*trace);
            std::cout << describeComponents(parts);
        } else if (command == "проверка") {
            const int source = graph.size() ? vertex(in) : 0;
            finish(in);
            std::cout << checkGraph(graph, source) << '\n';
        } else if (command == "замер") {
            const int source = vertex(in);
            const int repeats = integer<int>(word(in));
            finish(in);
            timing = compare(graph, source, repeats);
            std::cout << describeTiming(timing) << '\n';
        } else if (command == "csv") {
            std::string path;
            std::getline(in >> std::ws, path);
            if (path.empty()) throw std::invalid_argument("Укажите имя файла");
            if (!timing.repeats) throw std::logic_error("Сначала выполните замер текущего графа");
            exportTiming(timing, path);
            std::cout << "CSV сохранён в " << path << '\n';
        } else {
            throw std::invalid_argument("Неизвестная команда. Введите «помощь»");
        }
        return true;
    }
};
} // namespace

int main() {
    Console session;
    std::cout << std::setprecision(std::numeric_limits<double>::max_digits10) << "Алгоритмы на графах. Загружен пример.\n";
    help();
    session.execute("граф");
    std::string line;
    while (std::cout << "\n> " && std::getline(std::cin, line)) {
        try {
            // При чтении сценария с CRLF возврат каретки не входит в имя файла CSV.
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (!session.execute(line)) break;
        } catch (const std::exception& error) {
            std::cout << "Ошибка. " << error.what() << '\n';
        }
    }
}
