#include "flight_tree.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace lab05 {
    std::size_t Flight::live_count_ = 0;

    Flight::Flight(int departure, std::string number, std::string city, double price)
        : number_(std::move(number)), city_(std::move(city)),
          departure_(departure), price_(price) {
        if (departure < 0 || departure >= 24 * 60) {
            throw std::invalid_argument("Departure must be in [0, 1440)");
        }
        if (!std::isfinite(price) || price < 0) {
            throw std::invalid_argument("Price must be finite and nonnegative");
        }
        ++live_count_;
    }

    Flight::Flight(const Flight &other)
        : number_(other.number_), city_(other.city_),
          departure_(other.departure_), price_(other.price_) {
        ++live_count_;
    }

    Flight::Flight(Flight &&other) noexcept
        : number_(std::move(other.number_)), city_(std::move(other.city_)),
          departure_(other.departure_), price_(other.price_) {
        ++live_count_;
    }

    Flight::~Flight() {
        --live_count_;
    }

    const std::string &Flight::number() const noexcept { return number_; }
    const std::string &Flight::city() const noexcept { return city_; }
    int Flight::departure() const noexcept { return departure_; }
    double Flight::price() const noexcept { return price_; }
    std::size_t Flight::live_count() noexcept { return live_count_; }

    bool Flight::operator<(const Flight &other) const noexcept {
        return departure_ < other.departure_;
    }

    bool Flight::operator==(const Flight &other) const noexcept {
        return departure_ == other.departure_;
    }

    std::ostream &operator<<(std::ostream &output, const Flight &flight) {
        const auto flags = output.flags();
        const auto precision = output.precision();
        const auto fill = output.fill();
        output << flight.number() << ' ' << flight.city() << ' '
                << std::right << std::setfill('0') << std::setw(2)
                << flight.departure() / 60 << ':' << std::setw(2)
                << flight.departure() % 60 << ' ' << std::defaultfloat
                << std::setprecision(6) << flight.price();
        output.flags(flags);
        output.precision(precision);
        output.fill(fill);
        return output;
    }

    DepartureCityCriterion::DepartureCityCriterion(int lower, int upper,
                                                   std::string city)
        : lower_(lower), upper_(upper), city_(std::move(city)) {
        if (lower < 0 || upper > 24 * 60 || lower > upper) {
            throw std::invalid_argument("Invalid departure interval");
        }
    }

    bool DepartureCityCriterion::matches(const Flight &flight) const {
        return lower_ <= flight.departure() && flight.departure() < upper_
               && flight.city() == city_;
    }

    bool AllFlights::matches(const Flight &) const { return true; }

    FlightSelection::FlightSelection() noexcept = default;

    FlightSelection::FlightSelection(const FlightSelection &other)
        : size_(other.size_), capacity_(other.capacity_) {
        if (capacity_ > 0) {
            data_ = std::make_unique<std::weak_ptr<const Flight>[]>(capacity_);
        }
        for (std::size_t i = 0; i < size_; ++i) {
            data_[i] = other.data_[i];
        }
    }

    FlightSelection::FlightSelection(FlightSelection &&other) noexcept
        : data_(std::move(other.data_)), size_(std::exchange(other.size_, 0)),
          capacity_(std::exchange(other.capacity_, 0)) {
    }

    FlightSelection &FlightSelection::operator=(const FlightSelection &other) {
        FlightSelection copy(other);
        swap(copy);
        return *this;
    }

    FlightSelection &FlightSelection::operator=(FlightSelection &&other) noexcept {
        FlightSelection moved(std::move(other));
        swap(moved);
        return *this;
    }

    FlightSelection::~FlightSelection() = default;

    std::size_t FlightSelection::size() const noexcept { return size_; }
    std::size_t FlightSelection::capacity() const noexcept { return capacity_; }
    bool FlightSelection::empty() const noexcept { return size_ == 0; }

    const std::weak_ptr<const Flight> &FlightSelection::operator[](std::size_t index) const {
        if (index >= size_) {
            throw std::out_of_range("Selection index out of range");
        }
        return data_[index];
    }

    void FlightSelection::push_back(std::weak_ptr<const Flight> flight) {
        if (size_ == capacity_) {
            const auto limit = std::numeric_limits<std::size_t>::max()
                               / sizeof(std::weak_ptr<const Flight>);
            if (capacity_ > limit / 2) {
                throw std::length_error("Selection capacity overflow");
            }
            const auto next_capacity = capacity_ == 0 ? std::size_t{1} : capacity_ * 2;
            auto next = std::make_unique<std::weak_ptr<const Flight>[]>(next_capacity);
            for (std::size_t i = 0; i < size_; ++i) {
                next[i] = std::move(data_[i]);
            }
            data_ = std::move(next);
            capacity_ = next_capacity;
        }
        data_[size_++] = std::move(flight);
    }

    void FlightSelection::swap(FlightSelection &other) noexcept {
        data_.swap(other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    struct FlightTree::Node {
        explicit Node(Flight flight)
            : data(std::make_shared<Flight>(std::move(flight))) {
        }

        std::shared_ptr<Flight> data;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;
    };

    FlightTree::FlightTree() noexcept = default;

    FlightTree::FlightTree(FlightTree &&other) noexcept
        : root_(std::move(other.root_)), size_(std::exchange(other.size_, 0)) {
    }

    FlightTree &FlightTree::operator=(FlightTree &&other) noexcept {
        FlightTree moved(std::move(other));
        root_.swap(moved.root_);
        std::swap(size_, moved.size_);
        return *this;
    }

    FlightTree::~FlightTree() = default;

    bool FlightTree::insert(Flight flight) {
        if (!insert_node(root_, flight)) {
            return false;
        }
        ++size_;
        return true;
    }

    bool FlightTree::insert_node(std::unique_ptr<Node> &node, Flight &flight) {
        if (!node) {
            node = std::make_unique<Node>(std::move(flight));
            return true;
        }
        if (flight < *node->data) {
            return insert_node(node->left, flight);
        }
        if (*node->data < flight) {
            return insert_node(node->right, flight);
        }
        return false;
    }

    std::weak_ptr<const Flight> FlightTree::find(const Flight &key) const noexcept {
        return find_node(root_, key);
    }

    std::weak_ptr<const Flight> FlightTree::find_node(const std::unique_ptr<Node> &node,
                                                      const Flight &key) noexcept {
        if (!node) {
            return {};
        }
        if (key < *node->data) {
            return find_node(node->left, key);
        }
        if (*node->data < key) {
            return find_node(node->right, key);
        }
        return node->data;
    }

    bool FlightTree::erase(const Flight &key) {
        if (!erase_node(root_, key)) {
            return false;
        }
        --size_;
        return true;
    }

    bool FlightTree::erase_node(std::unique_ptr<Node> &node, const Flight &key) {
        if (!node) {
            return false;
        }
        if (key < *node->data) {
            return erase_node(node->left, key);
        }
        if (*node->data < key) {
            return erase_node(node->right, key);
        }
        if (!node->left || !node->right) {
            auto removed = std::move(node);
            node = removed->left ? std::move(removed->left) : std::move(removed->right);
        } else {
            node->data = extract_min(node->right);
        }
        return true;
    }

    std::shared_ptr<Flight> FlightTree::extract_min(std::unique_ptr<Node> &node) {
        if (node->left) {
            return extract_min(node->left);
        }
        auto removed = std::move(node);
        node = std::move(removed->right);
        return std::move(removed->data);
    }

    std::size_t FlightTree::size() const noexcept { return size_; }

    std::size_t FlightTree::node_height(const std::unique_ptr<Node> &node) noexcept {
        return node
                   ? 1 + std::max(node_height(node->left),
                                  node_height(node->right))
                   : 0;
    }

    std::size_t FlightTree::height() const noexcept { return node_height(root_); }

    void FlightTree::select_nodes(const std::unique_ptr<Node> &node, const FlightCriterion &criterion,
                                  FlightSelection &selection) {
        if (!node) {
            return;
        }
        select_nodes(node->left, criterion, selection);
        if (criterion.matches(*node->data)) {
            selection.push_back(node->data);
        }
        select_nodes(node->right, criterion, selection);
    }

    FlightSelection FlightTree::select(const FlightCriterion &criterion) const {
        FlightSelection selection;
        select_nodes(root_, criterion, selection);
        return selection;
    }

    void FlightTree::reverse_nodes(const std::unique_ptr<Node> &node, FlightSelection &selection) {
        if (!node) {
            return;
        }
        reverse_nodes(node->right, selection);
        selection.push_back(node->data);
        reverse_nodes(node->left, selection);
    }

    FlightSelection FlightTree::reverse_order() const {
        FlightSelection selection;
        reverse_nodes(root_, selection);
        return selection;
    }

    void print_selection(std::ostream &output, const FlightSelection &selection) {
        output << selection.size() << '\n';
        for (std::size_t i = 0; i < selection.size(); ++i) {
            if (const auto flight = selection[i].lock()) {
                output << *flight << '\n';
            } else {
                output << "[expired]\n";
            }
        }
    }
}
