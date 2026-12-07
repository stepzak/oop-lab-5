#include "flight_tree.hpp"

#include <gtest/gtest.h>

#include <initializer_list>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace lab05 {
    static_assert(!std::is_copy_constructible_v<FlightTree>);
    static_assert(!std::is_copy_assignable_v<FlightTree>);
    static_assert(std::is_nothrow_move_constructible_v<FlightTree>);
    static_assert(std::is_nothrow_move_assignable_v<FlightTree>);
    static_assert(std::is_abstract_v<FlightCriterion>);
    static_assert(std::has_virtual_destructor_v<FlightCriterion>);

    namespace {
        class FlightTest : public ::testing::Test {
        protected:
            void SetUp() override { ASSERT_EQ(Flight::live_count(), 0U); }
            void TearDown() override { EXPECT_EQ(Flight::live_count(), 0U); }

            static FlightTree make_tree() {
                FlightTree tree;
                tree.insert(Flight(600, "F3", "Москва", 6000));
                tree.insert(Flight(480, "F2", "Москва", 4800));
                tree.insert(Flight(840, "F6", "Санкт-Петербург", 8400));
                tree.insert(Flight(360, "F1", "Москва", 3600));
                tree.insert(Flight(540, "F4", "Казань", 5400));
                tree.insert(Flight(720, "F5", "Москва", 7200));
                tree.insert(Flight(960, "F7", "Москва", 9600));
                return tree;
            }

            static void expect_order(const FlightSelection &selection,
                                     std::initializer_list<int> expected) {
                ASSERT_EQ(selection.size(), expected.size());
                std::size_t i = 0;
                for (const int departure: expected) {
                    const auto flight = selection[i].lock();
                    ASSERT_TRUE(flight);
                    EXPECT_EQ(flight->departure(), departure);
                    ++i;
                }
            }
        };

        TEST_F(FlightTest, EmptyTree) {
            const FlightTree tree;
            EXPECT_EQ(tree.size(), 0U);
            EXPECT_EQ(tree.height(), 0U);
            EXPECT_TRUE(tree.find(Flight(600)).expired());
            EXPECT_TRUE(tree.select(AllFlights{}).empty());
            EXPECT_TRUE(tree.reverse_order().empty());
        }

        TEST_F(FlightTest, InsertionAndDuplicateKey) {
            FlightTree tree;
            EXPECT_TRUE(tree.insert(Flight(600, "A", "Москва", 100)));
            EXPECT_EQ(tree.size(), 1U);
            EXPECT_EQ(tree.height(), 1U);
            EXPECT_FALSE(tree.insert(Flight(600, "B", "Казань", 200)));
            EXPECT_EQ(tree.size(), 1U);
            EXPECT_EQ(Flight::live_count(), 1U);
            EXPECT_EQ(tree.find(Flight(600)).lock()->number(), "A");
        }

        TEST_F(FlightTest, FindReturnsStoredRecord) {
            const auto tree = make_tree();
            const auto flight = tree.find(Flight(480)).lock();
            ASSERT_TRUE(flight);
            EXPECT_EQ(flight->number(), "F2");
            EXPECT_EQ(flight->city(), "Москва");
            EXPECT_DOUBLE_EQ(flight->price(), 4800);
            EXPECT_EQ(flight.use_count(), 2);
            EXPECT_TRUE(tree.find(Flight(481)).expired());
        }

        TEST_F(FlightTest, HeightAndTraversalOrder) {
            const auto tree = make_tree();
            EXPECT_EQ(tree.height(), 3U);
            const std::initializer_list<int> ascending = {360, 480, 540, 600, 720, 840, 960};
            const std::initializer_list<int> descending = {960, 840, 720, 600, 540, 480, 360};
            expect_order(tree.select(AllFlights{}), ascending);
            expect_order(tree.reverse_order(), descending);
        }

        TEST_F(FlightTest, UnbalancedTree) {
            FlightTree tree;
            for (int i = 0; i < 64; ++i) {
                ASSERT_TRUE(tree.insert(Flight(i)));
            }
            EXPECT_EQ(tree.size(), 64U);
            EXPECT_EQ(tree.height(), 64U);
            for (int i = 0; i < 64; ++i) {
                ASSERT_TRUE(tree.erase(Flight(i)));
            }
            EXPECT_EQ(tree.size(), 0U);
            EXPECT_EQ(tree.height(), 0U);
        }

        TEST_F(FlightTest, EraseLeaf) {
            auto tree = make_tree();
            const auto leaf = tree.find(Flight(360));
            EXPECT_TRUE(tree.erase(Flight(360)));
            EXPECT_TRUE(leaf.expired());
            EXPECT_TRUE(tree.find(Flight(360)).expired());
            EXPECT_EQ(tree.size(), 6U);
            const std::initializer_list<int> expected = {480, 540, 600, 720, 840, 960};
            expect_order(tree.select(AllFlights{}), expected);
        }

        TEST_F(FlightTest, EraseNodeWithLeftChild) {
            auto tree = make_tree();
            ASSERT_TRUE(tree.erase(Flight(540)));
            ASSERT_TRUE(tree.erase(Flight(480)));
            EXPECT_EQ(tree.size(), 5U);
            const std::initializer_list<int> expected = {360, 600, 720, 840, 960};
            expect_order(tree.select(AllFlights{}), expected);
        }

        TEST_F(FlightTest, EraseNodeWithRightChild) {
            auto tree = make_tree();
            ASSERT_TRUE(tree.erase(Flight(360)));
            ASSERT_TRUE(tree.erase(Flight(480)));
            EXPECT_EQ(tree.size(), 5U);
            const std::initializer_list<int> expected = {540, 600, 720, 840, 960};
            expect_order(tree.select(AllFlights{}), expected);
        }

        TEST_F(FlightTest, EraseRootWithTwoChildrenPreservesSuccessorIdentity) {
            auto tree = make_tree();
            const auto removed = tree.find(Flight(600));
            const auto successor = tree.find(Flight(720));
            const auto selection = tree.select(AllFlights{});
            const auto before = Flight::live_count();
            ASSERT_TRUE(tree.erase(Flight(600)));
            EXPECT_EQ(Flight::live_count(), before - 1);
            EXPECT_EQ(tree.size(), 6U);
            EXPECT_TRUE(removed.expired());
            EXPECT_TRUE(selection[3].expired());
            ASSERT_FALSE(successor.expired());
            EXPECT_EQ(selection[4].lock(), successor.lock());
            EXPECT_EQ(successor.lock(), tree.find(Flight(720)).lock());
            const std::initializer_list<int> expected = {360, 480, 540, 720, 840, 960};
            expect_order(tree.select(AllFlights{}), expected);
        }

        TEST_F(FlightTest, EraseTwoChildrenWithImmediateSuccessor) {
            auto tree = make_tree();
            ASSERT_TRUE(tree.erase(Flight(480)));
            const std::initializer_list<int> expected = {360, 540, 600, 720, 840, 960};
            expect_order(tree.select(AllFlights{}), expected);
        }

        TEST_F(FlightTest, EraseSuccessorWithRightChild) {
            auto tree = make_tree();
            tree.insert(Flight(780, "F8", "Москва", 7800));
            ASSERT_TRUE(tree.erase(Flight(600)));
            const std::initializer_list<int> expected = {360, 480, 540, 720, 780, 840, 960};
            expect_order(tree.select(AllFlights{}), expected);
            EXPECT_EQ(tree.size(), 7U);
        }

        TEST_F(FlightTest, EraseRootWithOneChildAndLastNode) {
            FlightTree tree;
            tree.insert(Flight(600));
            tree.insert(Flight(480));
            ASSERT_TRUE(tree.erase(Flight(600)));
            EXPECT_EQ(tree.height(), 1U);
            ASSERT_TRUE(tree.erase(Flight(480)));
            EXPECT_EQ(tree.size(), 0U);
            EXPECT_EQ(tree.height(), 0U);
            EXPECT_EQ(Flight::live_count(), 0U);
            EXPECT_FALSE(tree.erase(Flight(480)));
        }

        TEST_F(FlightTest, EraseMissingKeyKeepsTreeUnchanged) {
            auto tree = make_tree();
            EXPECT_FALSE(tree.erase(Flight(601)));
            EXPECT_EQ(tree.size(), 7U);
            EXPECT_EQ(tree.height(), 3U);
            const std::initializer_list<int> expected = {360, 480, 540, 600, 720, 840, 960};
            expect_order(tree.select(AllFlights{}), expected);
        }

        TEST_F(FlightTest, VariantCriterionChecksTimeAndCity) {
            const auto tree = make_tree();
            const DepartureCityCriterion criterion(480, 840, "Москва");
            const auto selection = tree.select(criterion);
            const std::initializer_list<int> expected = {480, 600, 720};
            expect_order(selection, expected);
            for (std::size_t i = 0; i < selection.size(); ++i) {
                EXPECT_EQ(selection[i].lock()->city(), "Москва");
            }
        }

        TEST_F(FlightTest, IntervalIncludesLowerAndExcludesUpper) {
            const auto tree = make_tree();
            const std::initializer_list<int> expected = {480};
            expect_order(tree.select(DepartureCityCriterion(480, 600, "Москва")), expected);
            EXPECT_TRUE(tree.select(DepartureCityCriterion(480, 480, "Москва")).empty());
        }

        TEST_F(FlightTest, NoMatchesAndIndependentCriteria) {
            const auto tree = make_tree();
            EXPECT_TRUE(tree.select(DepartureCityCriterion(0, 1440, "Омск")).empty());
            EXPECT_EQ(tree.select(AllFlights{}).size(), 7U);
            EXPECT_EQ(tree.select(DepartureCityCriterion(480, 840, "Москва")).size(), 3U);
        }

        TEST_F(FlightTest, SelectionTraversesOnceWithoutChangingTree) {
            class CountingCriterion final : public FlightCriterion {
            public:
                bool matches(const Flight &) const override {
                    ++calls;
                    return true;
                }

                mutable std::size_t calls = 0;
            } criterion;

            const auto tree = make_tree();
            const auto before = Flight::live_count();
            const auto selection = tree.select(criterion);
            EXPECT_EQ(criterion.calls, tree.size());
            EXPECT_EQ(Flight::live_count(), before);
            EXPECT_EQ(tree.size(), 7U);
            EXPECT_EQ(tree.height(), 3U);
            const std::initializer_list<int> expected = {360, 480, 540, 600, 720, 840, 960};
            expect_order(selection, expected);
            expect_order(tree.select(AllFlights{}), expected);
        }

        TEST_F(FlightTest, SelectionCopiesOwnSeparateArrays) {
            auto tree = make_tree();
            auto original = tree.select(AllFlights{});
            FlightSelection copy(original);
            FlightSelection assigned;
            assigned = original;
            original.push_back(tree.find(Flight(600)));
            EXPECT_EQ(original.size(), 8U);
            EXPECT_EQ(copy.size(), 7U);
            EXPECT_EQ(assigned.size(), 7U);
            copy.push_back(tree.find(Flight(480)));
            assigned.push_back(tree.find(Flight(720)));
            EXPECT_EQ(original[7].lock(), tree.find(Flight(600)).lock());
            EXPECT_EQ(copy[7].lock(), tree.find(Flight(480)).lock());
            EXPECT_EQ(assigned[7].lock(), tree.find(Flight(720)).lock());
            ASSERT_TRUE(tree.erase(Flight(360)));
            EXPECT_TRUE(original[0].expired());
            EXPECT_TRUE(copy[0].expired());
            EXPECT_TRUE(assigned[0].expired());
            EXPECT_FALSE(copy[1].expired());
        }

        TEST_F(FlightTest, SelectionMoveConstructorAndAssignmentEmptySources) {
            const auto tree = make_tree();
            auto source = tree.select(AllFlights{});
            FlightSelection moved(std::move(source));
            EXPECT_TRUE(source.empty());
            EXPECT_EQ(source.capacity(), 0U);
            FlightSelection assigned;
            assigned.push_back({});
            assigned = std::move(moved);
            EXPECT_TRUE(moved.empty());
            EXPECT_EQ(moved.capacity(), 0U);
            const std::initializer_list<int> expected = {360, 480, 540, 600, 720, 840, 960};
            expect_order(assigned, expected);
            source.push_back(tree.find(Flight(600)));
            EXPECT_EQ(source.size(), 1U);
        }

        TEST_F(FlightTest, EmptySelectionCopyMoveAndIndexBounds) {
            FlightSelection empty;
            FlightSelection copy(empty);
            FlightSelection moved(std::move(copy));
            EXPECT_TRUE(empty.empty());
            EXPECT_TRUE(copy.empty());
            EXPECT_TRUE(moved.empty());
            EXPECT_EQ(empty.capacity(), 0U);
            EXPECT_THROW(empty[0], std::out_of_range);
            moved.push_back({});
            EXPECT_TRUE(moved[0].expired());
            EXPECT_THROW(moved[1], std::out_of_range);
            moved = empty;
            EXPECT_TRUE(moved.empty());
        }

        TEST_F(FlightTest, SelectionCapacityDoubles) {
            FlightSelection selection;
            std::size_t expected_capacity = 0;
            for (std::size_t i = 0; i < 65; ++i) {
                if (i == expected_capacity) {
                    expected_capacity = expected_capacity == 0 ? 1 : expected_capacity * 2;
                }
                selection.push_back({});
                EXPECT_EQ(selection.size(), i + 1);
                EXPECT_EQ(selection.capacity(), expected_capacity);
            }
        }

        TEST_F(FlightTest, SelfAssignmentKeepsSelectionAndTree) {
            auto tree = make_tree();
            auto selection = tree.select(AllFlights{});
            auto &selection_alias = selection;
            selection = selection_alias;
            selection = std::move(selection_alias);
            auto &tree_alias = tree;
            tree = std::move(tree_alias);
            EXPECT_EQ(tree.size(), 7U);
            const std::initializer_list<int> expected = {360, 480, 540, 600, 720, 840, 960};
            expect_order(selection, expected);
            expect_order(tree.select(AllFlights{}), expected);
        }

        TEST_F(FlightTest, TreeMoveConstructorPreservesObserversAndEmptiesSource) {
            auto source = make_tree();
            const auto observer = source.find(Flight(600));
            const auto selection = source.select(AllFlights{});
            FlightTree destination(std::move(source));
            EXPECT_EQ(source.size(), 0U);
            EXPECT_EQ(source.height(), 0U);
            EXPECT_TRUE(source.find(Flight(600)).expired());
            EXPECT_EQ(destination.size(), 7U);
            EXPECT_FALSE(observer.expired());
            EXPECT_EQ(observer.lock(), destination.find(Flight(600)).lock());
            EXPECT_FALSE(selection[3].expired());
            EXPECT_TRUE(source.insert(Flight(600)));
            EXPECT_EQ(source.size(), 1U);
        }

        TEST_F(FlightTest, TreeMoveAssignmentReleasesOldRecords) {
            auto source = make_tree();
            FlightTree destination;
            destination.insert(Flight(60));
            const auto old = destination.find(Flight(60));
            const auto observer = source.find(Flight(600));
            destination = std::move(source);
            EXPECT_TRUE(old.expired());
            EXPECT_FALSE(observer.expired());
            EXPECT_EQ(source.size(), 0U);
            EXPECT_EQ(source.height(), 0U);
            EXPECT_EQ(destination.size(), 7U);
            EXPECT_EQ(Flight::live_count(), 7U);
        }

        TEST_F(FlightTest, SelectionDoesNotKeepRecordsAlive) {
            FlightSelection selection;
            std::weak_ptr<const Flight> observer; {
                auto tree = make_tree();
                observer = tree.find(Flight(600));
                selection = tree.select(AllFlights{});
                ASSERT_TRUE(tree.erase(Flight(600)));
                EXPECT_EQ(selection.size(), 7U);
                EXPECT_TRUE(selection[3].expired());
                EXPECT_TRUE(observer.expired());
                EXPECT_EQ(Flight::live_count(), 6U);
            }
            EXPECT_EQ(Flight::live_count(), 0U);
            EXPECT_EQ(selection.size(), 7U);
            for (std::size_t i = 0; i < selection.size(); ++i) {
                EXPECT_TRUE(selection[i].expired());
            }
        }

        TEST_F(FlightTest, RecordConstructorsAndAssignmentsMaintainLiveCounter) { {
                Flight original(600, "A", "Москва", 100);
                Flight copied(original);
                Flight moved(std::move(copied));
                EXPECT_EQ(Flight::live_count(), 3U);
                copied = original;
                moved = std::move(copied);
                EXPECT_EQ(Flight::live_count(), 3U);
                EXPECT_EQ(moved.number(), "A");
            }
            EXPECT_EQ(Flight::live_count(), 0U);
        }

        TEST_F(FlightTest, ComparisonOnlyUsesDeparture) {
            const Flight first(600, "A", "Москва", 100);
            const Flight second(600, "B", "Казань", 200);
            const Flight later(601);
            EXPECT_EQ(first, second);
            EXPECT_FALSE(first < second);
            EXPECT_FALSE(second < first);
            EXPECT_TRUE(first < later);
            EXPECT_FALSE(later < first);
        }

        TEST_F(FlightTest, InvalidRecordsAndCriteriaAreRejected) {
            EXPECT_THROW(Flight(-1), std::invalid_argument);
            EXPECT_THROW(Flight(1440), std::invalid_argument);
            EXPECT_THROW(Flight(600, "A", "B", -1), std::invalid_argument);
            EXPECT_THROW(Flight(600, "A", "B", std::numeric_limits<double>::infinity()),
                         std::invalid_argument);
            EXPECT_THROW(Flight(600, "A", "B", std::numeric_limits<double>::quiet_NaN()),
                         std::invalid_argument);
            EXPECT_THROW(DepartureCityCriterion(-1, 600, "B"), std::invalid_argument);
            EXPECT_THROW(DepartureCityCriterion(0, 1441, "B"), std::invalid_argument);
            EXPECT_THROW(DepartureCityCriterion(600, 480, "B"), std::invalid_argument);
            EXPECT_EQ(Flight::live_count(), 0U);
        }

        TEST_F(FlightTest, FullDayCriterionIncludesBothEndsOfDay) {
            FlightTree tree;
            tree.insert(Flight(0, "A", "Москва", 0));
            tree.insert(Flight(1439, "B", "Москва", 100));
            const std::initializer_list<int> expected = {0, 1439};
            expect_order(tree.select(DepartureCityCriterion(0, 1440, "Москва")), expected);
        }

        TEST_F(FlightTest, OutputHandlesExpiredReferences) {
            FlightTree tree;
            tree.insert(Flight(485, "SU100", "Москва", 1234.56789));
            const auto selection = tree.select(AllFlights{});
            std::ostringstream before;
            print_selection(before, selection);
            EXPECT_EQ(before.str(), "1\nSU100 Москва 08:05 1234.57\n");
            ASSERT_TRUE(tree.erase(Flight(485)));
            std::ostringstream after;
            print_selection(after, selection);
            EXPECT_EQ(after.str(), "1\n[expired]\n");
        }
    }
}
