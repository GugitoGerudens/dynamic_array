#include "Array.h"

#include <gtest/gtest.h>

#include <string>
#include <utility>

namespace {

struct Tracker {
    static int alive;

    int value;

    explicit Tracker(int v = 0) : value(v) { ++alive; }

    Tracker(const Tracker& other) : value(other.value) { ++alive; }

    Tracker(Tracker&& other) noexcept : value(other.value) { ++alive; }

    ~Tracker() { --alive; }

    Tracker& operator=(const Tracker& other) {
        value = other.value;
        return *this;
    }

    Tracker& operator=(Tracker&& other) noexcept {
        value = other.value;
        return *this;
    }
};

int Tracker::alive = 0;

struct Counted {
    static int copies;
    static int moves;

    int value;

    explicit Counted(int v) : value(v) {}

    Counted(const Counted& other) : value(other.value) { ++copies; }

    Counted(Counted&& other) noexcept : value(other.value) {
        other.value = -1;
        ++moves;
    }

    Counted& operator=(const Counted& other) {
        value = other.value;
        ++copies;
        return *this;
    }

    Counted& operator=(Counted&& other) noexcept {
        value = other.value;
        other.value = -1;
        ++moves;
        return *this;
    }
};

int Counted::copies = 0;
int Counted::moves = 0;

struct CopyPreferred {
    int value;

    explicit CopyPreferred(int v) : value(v) {}

    CopyPreferred(const CopyPreferred& other) : value(other.value) {}

    CopyPreferred(CopyPreferred&& other) : value(other.value) {}

    CopyPreferred& operator=(const CopyPreferred& other) {
        value = other.value;
        return *this;
    }

    CopyPreferred& operator=(CopyPreferred&& other) {
        value = other.value;
        return *this;
    }
};

}

TEST(ArrayTest, EmptyArrayHasSizeZero) {
    Array<int> array;
    EXPECT_EQ(array.size(), 0);
    EXPECT_FALSE(array.iterator().hasNext());
    EXPECT_FALSE(array.reverseIterator().hasNext());
}

TEST(ArrayTest, InsertAtEndStoresValuesAndReturnsIndex) {
    Array<int> array;
    for (int i = 0; i < 10; ++i) {
        EXPECT_EQ(array.insert(i + 1), i);
    }
    EXPECT_EQ(array.size(), 10);
    for (int i = 0; i < array.size(); ++i) {
        array[i] *= 2;
    }
    for (int i = 0; i < array.size(); ++i) {
        EXPECT_EQ(array[i], (i + 1) * 2);
    }
}

TEST(ArrayTest, InsertAtBeginMiddleAndEnd) {
    Array<int> array(4);
    array.insert(10);
    array.insert(30);
    array.insert(1, 20);
    array.insert(0, 5);
    array.insert(array.size(), 40);

    ASSERT_EQ(array.size(), 5);
    EXPECT_EQ(array[0], 5);
    EXPECT_EQ(array[1], 10);
    EXPECT_EQ(array[2], 20);
    EXPECT_EQ(array[3], 30);
    EXPECT_EQ(array[4], 40);
}

TEST(ArrayTest, RemoveFromBeginMiddleAndEnd) {
    Array<int> array;
    for (int value = 1; value <= 5; ++value) {
        array.insert(value);
    }

    array.remove(0);
    ASSERT_EQ(array.size(), 4);
    EXPECT_EQ(array[0], 2);

    array.remove(1);
    ASSERT_EQ(array.size(), 3);
    EXPECT_EQ(array[0], 2);
    EXPECT_EQ(array[1], 4);
    EXPECT_EQ(array[2], 5);

    array.remove(array.size() - 1);
    ASSERT_EQ(array.size(), 2);
    EXPECT_EQ(array[0], 2);
    EXPECT_EQ(array[1], 4);
}

TEST(ArrayTest, CopyIsIndependent) {
    Array<std::string> original;
    original.insert("one");
    original.insert("two");
    original.insert("three");

    Array<std::string> copy(original);
    copy[1] = "changed";
    copy.insert("four");

    EXPECT_EQ(original.size(), 3);
    EXPECT_EQ(original[0], "one");
    EXPECT_EQ(original[1], "two");
    EXPECT_EQ(original[2], "three");
    EXPECT_EQ(copy[1], "changed");
    EXPECT_EQ(copy[3], "four");
}

TEST(ArrayTest, AssignmentReplacesBuffer) {
    Array<std::string> left;
    left.insert("old");
    Array<std::string> right;
    right.insert("new-a");
    right.insert("new-b");

    left = right;
    right[0] = "mutated";

    ASSERT_EQ(left.size(), 2);
    EXPECT_EQ(left[0], "new-a");
    EXPECT_EQ(left[1], "new-b");
    EXPECT_EQ(right[0], "mutated");
}

TEST(ArrayTest, SelfAssignmentKeepsElements) {
    Array<std::string> array;
    array.insert("same");
    array.insert("values");

    array = array;

    ASSERT_EQ(array.size(), 2);
    EXPECT_EQ(array[0], "same");
    EXPECT_EQ(array[1], "values");
}

TEST(ArrayTest, MoveConstructorLeavesSourceEmpty) {
    Array<std::string> source;
    source.insert("alpha");
    source.insert("beta");

    Array<std::string> moved(std::move(source));

    ASSERT_EQ(moved.size(), 2);
    EXPECT_EQ(moved[0], "alpha");
    EXPECT_EQ(moved[1], "beta");
    EXPECT_EQ(source.size(), 0);
    EXPECT_FALSE(source.iterator().hasNext());

    source.insert("again");
    EXPECT_EQ(source.size(), 1);
    EXPECT_EQ(source[0], "again");
}

TEST(ArrayTest, MoveAssignmentTransfersElements) {
    Array<std::string> source;
    source.insert("left");
    Array<std::string> target;
    target.insert("gone");

    target = std::move(source);

    ASSERT_EQ(target.size(), 1);
    EXPECT_EQ(target[0], "left");
    EXPECT_EQ(source.size(), 0);
}

TEST(ArrayTest, IteratorVisitsEveryElementIncludingLast) {
    Array<int> array;
    for (int value = 1; value <= 5; ++value) {
        array.insert(value);
    }

    int expected = 1;
    int count = 0;
    for (auto it = array.iterator(); it.hasNext(); it.next()) {
        EXPECT_EQ(it.get(), expected);
        ++expected;
        ++count;
    }
    EXPECT_EQ(count, 5);
    EXPECT_EQ(expected, 6);
}

TEST(ArrayTest, ReverseIteratorVisitsEveryElementIncludingFirst) {
    Array<int> array;
    for (int value = 1; value <= 4; ++value) {
        array.insert(value);
    }

    int expected = 4;
    int count = 0;
    for (auto it = array.reverseIterator(); it.hasNext(); it.next()) {
        EXPECT_EQ(it.get(), expected);
        --expected;
        ++count;
    }
    EXPECT_EQ(count, 4);
    EXPECT_EQ(expected, 0);
}

TEST(ArrayTest, IteratorSetChangesCurrentElement) {
    Array<int> array;
    array.insert(3);
    array.insert(4);
    auto it = array.iterator();
    it.next();
    it.set(9);
    EXPECT_EQ(array[1], 9);
}

TEST(ArrayTest, ConstIteratorReadsOnly) {
    Array<int> array;
    array.insert(7);
    array.insert(8);
    const Array<int>& view = array;

    int sum = 0;
    for (auto it = view.iterator(); it.hasNext(); it.next()) {
        sum += it.get();
    }
    EXPECT_EQ(sum, 15);

    auto reverse = view.reverseIterator();
    ASSERT_TRUE(reverse.hasNext());
    EXPECT_EQ(reverse.get(), 8);
}

TEST(ArrayTest, StringsStayValidAfterGrowth) {
    Array<std::string> array(2);
    const int count = 20;
    for (int i = 0; i < count; ++i) {
        array.insert("bushel-" + std::to_string(i) + "-wheat");
    }

    ASSERT_EQ(array.size(), count);
    for (int i = 0; i < count; ++i) {
        EXPECT_EQ(array[i], "bushel-" + std::to_string(i) + "-wheat");
    }

    Array<std::string> copy = array;
    copy.remove(0);
    copy.remove(copy.size() / 2);
    copy.remove(copy.size() - 1);
    EXPECT_EQ(array.size(), count);
    EXPECT_EQ(array[0], "bushel-0-wheat");
    EXPECT_EQ(array[count - 1], "bushel-" + std::to_string(count - 1) + "-wheat");
    EXPECT_EQ(copy.size(), count - 3);
}

TEST(ArrayTest, InsertElementTakenFromSameArray) {
    Array<std::string> array(4);
    array.insert("a");
    array.insert("b");
    array.insert("c");
    array.insert(0, array[2]);

    ASSERT_EQ(array.size(), 4);
    EXPECT_EQ(array[0], "c");
    EXPECT_EQ(array[1], "a");
    EXPECT_EQ(array[2], "b");
    EXPECT_EQ(array[3], "c");

    Array<std::string> growing(2);
    growing.insert("a");
    growing.insert("b");
    growing.insert(0, growing[1]);

    ASSERT_EQ(growing.size(), 3);
    EXPECT_EQ(growing[0], "b");
    EXPECT_EQ(growing[1], "a");
    EXPECT_EQ(growing[2], "b");
}

TEST(ArrayTest, GrowthMovesNoexceptElements) {
    Counted::copies = 0;
    Counted::moves = 0;

    Array<Counted> array(1);
    array.insert(Counted(1));
    array.insert(Counted(2));

    EXPECT_EQ(array.size(), 2);
    EXPECT_EQ(array[0].value, 1);
    EXPECT_EQ(array[1].value, 2);
    EXPECT_GT(Counted::moves, 0);
    EXPECT_GT(Counted::copies, 0);
}

TEST(ArrayTest, ThrowingMoveFallsBackToCopy) {
    Array<CopyPreferred> array(1);
    array.insert(CopyPreferred(4));
    array.insert(CopyPreferred(5));
    array.insert(0, array[1]);

    ASSERT_EQ(array.size(), 3);
    EXPECT_EQ(array[0].value, 5);
    EXPECT_EQ(array[1].value, 4);
    EXPECT_EQ(array[2].value, 5);
}

TEST(ArrayTest, DestructorDestroysEveryElement) {
    Tracker::alive = 0;
    {
        Array<Tracker> array(2);
        array.insert(Tracker(1));
        array.insert(Tracker(2));
        array.insert(Tracker(3));
        array.remove(1);
        EXPECT_GT(Tracker::alive, 0);
    }
    EXPECT_EQ(Tracker::alive, 0);
}
