#include "application.h"

#include <iomanip>
#include <limits>
#include <sstream>

namespace lab {

Graph<double> exampleGraph() {
    Graph<double> graph(4);
    graph.addEdge(0, 1, 2);
    graph.addEdge(1, 2, 1);
    graph.addEdge(0, 2, 7);
    return graph;
}

std::string describeGraph(const Graph<double>& graph) {
    std::ostringstream out;
    out << std::setprecision(std::numeric_limits<double>::max_digits10) << "Вершины (" << graph.size() << ")";
    for (int u = 0; u < graph.size(); ++u)
        out << " " << vertexName(u);
    out << "\nРёбра (" << graph.edgeCount() << ")\n";
    for (int u = 0; u < graph.size(); ++u) {
        const Sequence<Edge<double>>& list = graph.neighbors(u);
        for (int i = 0; i < list.GetLength(); ++i) {
            const Edge<double>& edge = list[i];
            if (edge.to > u)
                out << vertexName(u) << " — " << vertexName(edge.to) << "    " << edge.weight << '\n';
        }
    }
    return out.str();
}

// Журнал хранит только числа. Названия вершин и формулировки нужны при показе.
std::string describeTrace(const Trace<double>& trace) {
    std::ostringstream out;
    out << std::setprecision(std::numeric_limits<double>::max_digits10);
    for (int i = 0; i < trace.GetLength(); ++i) {
        const Step<double>& step = trace[i];
        switch (step.kind) {
            case StepKind::Source:
                out << "Источник " << vertexName(step.vertex) << " = 0";
                break;
            case StepKind::Settle:
                out << "Фиксируем " << vertexName(step.vertex) << " = " << step.value;
                break;
            case StepKind::Discover:
            case StepKind::Improve:
                out << "  " << vertexName(step.vertex) << " → " << vertexName(step.to)
                    << "   " << step.base << " + " << step.weight << " = " << step.value;
                if (step.kind == StepKind::Improve) out << " (было " << step.previous << ")";
                break;
            case StepKind::Pass:
                out << "Проход " << step.vertex;
                break;
            case StepKind::Stable:
                out << "Улучшений нет, поиск завершён.";
                break;
            case StepKind::Component:
                out << "Компонента " << step.to << ", начало " << vertexName(step.vertex);
                break;
            case StepKind::Enqueue:
                out << "  В очередь " << vertexName(step.vertex);
                break;
            case StepKind::Dequeue:
                out << "Извлекаем " << vertexName(step.vertex);
                break;
        }
        out << '\n';
    }
    return out.str();
}

std::string describePaths(const Paths<double>& paths, int target) {
    const DynamicArray<int> route = paths.pathTo(target);
    std::ostringstream out;
    out << std::setprecision(std::numeric_limits<double>::max_digits10);
    if (route.GetSize() == 0) {
        out << "Пути из " << vertexName(paths.source()) << " в " << vertexName(target) << " нет.";
    } else {
        for (int i = 0; i < route.GetSize(); ++i) {
            if (i) out << " → ";
            out << vertexName(route[i]);
        }
        out << "    Стоимость " << paths.distance(target);
    }
    out << "\n\nРасстояния от " << vertexName(paths.source()) << '\n';
    for (int v = 0; v < paths.size(); ++v) {
        out << vertexName(v) << "    ";
        if (paths.reachable(v)) out << paths.distance(v);
        else out << "недостижима";
        out << '\n';
    }
    return out.str();
}

std::string describeComponents(const Components& parts) {
    std::ostringstream out;
    out << "Компонент связности — " << parts.count() << '\n';
    // Формируем каждую строку за один обход массива меток.
    DynamicArray<std::string> groups(parts.count());
    for (int i = 0; i < parts.size(); ++i) {
        std::string& group = groups[parts.label(i)];
        if (!group.empty()) group += ", ";
        group += vertexName(i);
    }
    for (int i = 0; i < parts.count(); ++i)
        out << i + 1 << ". {" << groups[i] << "}\n";
    return out.str();
}

std::string checkGraph(const Graph<double>& graph, int source) {
    verify(graph, source);
    if (!graph.size()) return "Проверено. В пустом графе нет компонент.";
    std::string message = "Проверено. Расстояния от " + vertexName(source) +
                          " совпали, маршруты и компоненты корректны.";
    if (graph.size() <= referenceLimit)
        return message + " Выполнена сверка с алгоритмом Флойда — Уоршелла.";
    return message + " Независимая матричная проверка доступна до " +
           std::to_string(referenceLimit) + " вершин.";
}

} // namespace lab
