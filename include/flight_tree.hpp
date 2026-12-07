#pragma once

#include <cstddef>
#include <iosfwd>
#include <memory>
#include <string>

namespace lab05 {
    class Flight {
    public:
        explicit Flight(int departure, std::string number = {},
                        std::string city = {}, double price = 0.0);

        Flight(const Flight &other);

        Flight(Flight &&other) noexcept;

        Flight &operator=(const Flight &other) = default;

        Flight &operator=(Flight &&other) noexcept = default;

        ~Flight();

        [[nodiscard]] const std::string &number() const noexcept;

        [[nodiscard]] const std::string &city() const noexcept;

        [[nodiscard]] int departure() const noexcept;

        [[nodiscard]] double price() const noexcept;

        static std::size_t live_count() noexcept;

        bool operator<(const Flight &other) const noexcept;

        bool operator==(const Flight &other) const noexcept;

    private:
        std::string number_;
        std::string city_;
        int departure_;
        double price_;
        static std::size_t live_count_;
    };

    std::ostream &operator<<(std::ostream &output, const Flight &flight);

    class FlightCriterion {
    public:
        virtual ~FlightCriterion() = default;

        [[nodiscard]] virtual bool matches(const Flight &flight) const = 0;
    };

    class DepartureCityCriterion final : public FlightCriterion {
    public:
        DepartureCityCriterion(int lower, int upper, std::string city);

        [[nodiscard]] bool matches(const Flight &flight) const override;

    private:
        int lower_;
        int upper_;
        std::string city_;
    };

    class AllFlights final : public FlightCriterion {
    public:
        [[nodiscard]] bool matches(const Flight &flight) const override;
    };

    class FlightSelection {
    public:
        FlightSelection() noexcept;

        FlightSelection(const FlightSelection &other);

        FlightSelection(FlightSelection &&other) noexcept;

        FlightSelection &operator=(const FlightSelection &other);

        FlightSelection &operator=(FlightSelection &&other) noexcept;

        ~FlightSelection();

        [[nodiscard]] std::size_t size() const noexcept;

        [[nodiscard]] std::size_t capacity() const noexcept;

        [[nodiscard]] bool empty() const noexcept;

        const std::weak_ptr<const Flight> &operator[](std::size_t index) const;

        void push_back(std::weak_ptr<const Flight> flight);

        void swap(FlightSelection &other) noexcept;

    private:
        std::unique_ptr<std::weak_ptr<const Flight>[]> data_;
        std::size_t size_ = 0;
        std::size_t capacity_ = 0;
    };

    class FlightTree {
    public:
        FlightTree() noexcept;

        FlightTree(const FlightTree &) = delete;

        FlightTree &operator=(const FlightTree &) = delete;

        FlightTree(FlightTree &&other) noexcept;

        FlightTree &operator=(FlightTree &&other) noexcept;

        ~FlightTree();

        bool insert(Flight flight);

        [[nodiscard]] std::weak_ptr<const Flight> find(const Flight &key) const noexcept;

        bool erase(const Flight &key);

        [[nodiscard]] std::size_t size() const noexcept;

        [[nodiscard]] std::size_t height() const noexcept;

        [[nodiscard]] FlightSelection select(const FlightCriterion &criterion) const;

        [[nodiscard]] FlightSelection reverse_order() const;

    private:
        struct Node;
        std::unique_ptr<Node> root_;
        std::size_t size_ = 0;

        static bool insert_node(std::unique_ptr<Node> &node, Flight &flight);

        static std::weak_ptr<const Flight> find_node(const std::unique_ptr<Node> &node,
                                                     const Flight &key) noexcept;

        static bool erase_node(std::unique_ptr<Node> &node, const Flight &key);

        static std::shared_ptr<Flight> extract_min(std::unique_ptr<Node> &node);

        static std::size_t node_height(const std::unique_ptr<Node> &node) noexcept;

        static void select_nodes(const std::unique_ptr<Node> &node, const FlightCriterion &criterion,
                                 FlightSelection &selection);

        static void reverse_nodes(const std::unique_ptr<Node> &node, FlightSelection &selection);
    };

    void print_selection(std::ostream &output, const FlightSelection &selection);
}
