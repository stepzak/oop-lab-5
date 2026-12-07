#include "../include/flight_tree.hpp"

#include <iostream>

int main() {
    using lab05::AllFlights;
    using lab05::DepartureCityCriterion;
    using lab05::Flight;
    using lab05::FlightSelection;
    using lab05::FlightTree;

    FlightSelection selection; {
        FlightTree tree;
        tree.insert(Flight(660, "SU104", "Москва", 7200));
        tree.insert(Flight(480, "SU102", "Москва", 5400));
        tree.insert(Flight(840, "SU106", "Санкт-Петербург", 8100));
        tree.insert(Flight(360, "SU101", "Москва", 4300));
        tree.insert(Flight(570, "SU103", "Казань", 6100));
        tree.insert(Flight(720, "SU105", "Москва", 7600));

        std::cout << "Симметричный обход:\n";
        print_selection(std::cout, tree.select(AllFlights{}));
        std::cout << "Обратный обход:\n";
        print_selection(std::cout, tree.reverse_order());

        const DepartureCityCriterion criterion(480, 720, "Москва");
        selection = tree.select(criterion);
        std::cout << "Вылет в [08:00, 12:00), город Москва:\n";
        print_selection(std::cout, selection);

        tree.erase(Flight(660));
        std::cout << "После удаления рейса с вылетом в 11:00:\n";
        print_selection(std::cout, selection);
    }
    std::cout << "После уничтожения дерева:\n";
    print_selection(std::cout, selection);
    std::cout << "Живых записей: " << Flight::live_count() << '\n';
}
