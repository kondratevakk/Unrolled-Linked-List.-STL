#include <unrolled_list.h>

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <vector>
#include <list>

/*
    В данном файле представлен ряд тестов, где используются (вместе, раздельно и по-очереди):
        - push_back
        - push_front
        - insert
    Методы применяются на unrolled_list и на std::list.
    Ожидается, что в итоге порядок элементов в контейнерах будут идентичен
*/

TEST(UnrolledLinkedList, pushBack) {
    std::list<int> std_list;
    unrolled_list<int> unrolled_list;

    for (int i = 0; i < 1000; ++i) {
        std_list.push_back(i);
        unrolled_list.push_back(i);
    }

    ASSERT_THAT(unrolled_list, ::testing::ElementsAreArray(std_list));
}

TEST(UnrolledLinkedList, pushFront) {
    std::list<int> std_list;
    unrolled_list<int> unrolled_list;

    for (int i = 0; i < 1000; ++i) {
        std_list.push_front(i);
        unrolled_list.push_front(i);
    }

    ASSERT_THAT(unrolled_list, ::testing::ElementsAreArray(std_list));
}

TEST(UnrolledLinkedList, pushMixed) {
    std::list<int> std_list;
    unrolled_list<int> unrolled_list;

    for (int i = 0; i < 1000; ++i) {
        if (i % 2 == 0) {
            std_list.push_front(i);
            unrolled_list.push_front(i);
        } else {
            std_list.push_back(i);
            unrolled_list.push_back(i);
        }
    }

    ASSERT_THAT(unrolled_list, ::testing::ElementsAreArray(std_list));
}

TEST(UnrolledLinkedList, insertAndPushMixed) {
    std::list<int> std_list;
    unrolled_list<int> unrolled_list;

    for (int i = 0; i < 1000; ++i) {
        if (i % 3 == 0) {
            std_list.push_front(i);
            unrolled_list.push_front(i);
        } else if (i % 3 == 1) {
            std_list.push_back(i);
            unrolled_list.push_back(i);
        } else {
            auto std_it = std_list.begin();
            auto unrolled_it = unrolled_list.begin();
            std::advance(std_it, std_list.size() / 2);
            std::advance(unrolled_it, std_list.size() / 2);
            std_list.insert(std_it, i);
            unrolled_list.insert(unrolled_it, i);
        }
    }

    ASSERT_THAT(unrolled_list, ::testing::ElementsAreArray(std_list));
}

TEST(UnrolledLinkedList, popFrontBack) {
    std::list<int> std_list;
    unrolled_list<int> unrolled_list;

    for (int i = 0; i < 1000; ++i) {
        std_list.push_back(i);
        unrolled_list.push_back(i);
    }

    for (int i = 0; i < 500; ++i) {
        if (i % 2 == 0) {
            std_list.pop_back();
            unrolled_list.pop_back();
        } else {
            std_list.pop_front();
            unrolled_list.pop_front();
        }
    }

    ASSERT_THAT(unrolled_list, ::testing::ElementsAreArray(std_list));

    for (int i = 0; i < 500; ++i) {
        std_list.pop_back();
        unrolled_list.pop_back();
    }

    ASSERT_TRUE(unrolled_list.empty());
}

////////////////////////////////////////////// 

TEST(UnrolledLinkedList, Clear) {
    unrolled_list<int> list;

    for (int i = 0; i < 100; ++i) {
        list.push_back(i);
    }

    ASSERT_FALSE(list.empty());
    ASSERT_EQ(list.size(), 100);

    list.clear();

    ASSERT_TRUE(list.empty());
    ASSERT_EQ(list.size(), 0);

    list.push_back(42);
    ASSERT_EQ(list.size(), 1);
    ASSERT_EQ(list.front(), 42);
}

TEST(UnrolledLinkedList, PopFront) {
    unrolled_list<int> list;

    for (int i = 0; i < 10; ++i) {
        list.push_back(i);
    }

    for (int i = 0; i < 5; ++i) {
        list.pop_front();
    }

    ASSERT_EQ(list.size(), 5);
    ASSERT_EQ(list.front(), 5);

    for (int i = 0; i < 5; ++i) {
        list.pop_front();
    }

    ASSERT_TRUE(list.empty());

    ASSERT_THROW(list.pop_front(), std::out_of_range);
}

TEST(UnrolledLinkedList, PopBack) {
    unrolled_list<int> list;

    for (int i = 0; i < 10; ++i) {
        list.push_back(i);
    }

    for (int i = 0; i < 5; ++i) {
        list.pop_back();
    }

    ASSERT_EQ(list.size(), 5);
    ASSERT_EQ(list.back(), 4);

    for (int i = 0; i < 5; ++i) {
        list.pop_back();
    }

    ASSERT_TRUE(list.empty());

    ASSERT_THROW(list.pop_back(), std::out_of_range);
}

TEST(UnrolledListTest, DefaultConstructor) {
    unrolled_list<int> list;
    EXPECT_EQ(list.size(), 0);
    EXPECT_TRUE(list.empty());
}

TEST(UnrolledListTest, InitializerListConstructor) {
    unrolled_list<int> list = {1, 2, 3, 4, 5};
    EXPECT_EQ(list.size(), 5);
    EXPECT_EQ(list.front(), 1);
    EXPECT_EQ(list.back(), 5);
}

TEST(UnrolledListTest, CopyConstructor) {
    unrolled_list<int> list = {1, 2, 3};
    unrolled_list<int> copy(list);
    EXPECT_EQ(copy.size(), 3);
    EXPECT_EQ(copy.front(), 1);
    EXPECT_EQ(copy.back(), 3);
}

TEST(UnrolledListTest, MoveConstructor) {
    unrolled_list<int> list = {1, 2, 3};
    unrolled_list<int> moved(std::move(list));
    EXPECT_EQ(moved.size(), 3);
    EXPECT_EQ(moved.front(), 1);
    EXPECT_EQ(moved.back(), 3);
    EXPECT_TRUE(list.empty());  
}

TEST(UnrolledListTest, AssignmentOperator) {
    unrolled_list<int> list = {1, 2, 3};
    unrolled_list<int> copy;
    copy = list;
    EXPECT_EQ(copy.size(), 3);
    EXPECT_EQ(copy.front(), 1);
    EXPECT_EQ(copy.back(), 3);
}

TEST(UnrolledListTest, PushBackAndFront) {
    unrolled_list<int> list;
    list.push_back(1);
    list.push_back(2);
    list.push_front(0);
    EXPECT_EQ(list.size(), 3);
    EXPECT_EQ(list.front(), 0);
    EXPECT_EQ(list.back(), 2);
}

TEST(UnrolledListTest, PopBackAndFront) {
    unrolled_list<int> list = {1, 2, 3};
    list.pop_front();
    EXPECT_EQ(list.size(), 2);
    EXPECT_EQ(list.front(), 2);
    list.pop_back();
    EXPECT_EQ(list.size(), 1);
    EXPECT_EQ(list.back(), 2);
}

TEST(UnrolledListTest, Insert) {
    unrolled_list<int> list = {1, 3};
    auto it = list.begin();
    ++it;
    list.insert(it, 2);
    EXPECT_EQ(list.size(), 3);
    EXPECT_EQ(list.front(), 1);
    EXPECT_EQ(list.back(), 3);
    auto check_it = list.begin();
    ++check_it;
    EXPECT_EQ(*check_it, 2);
}

TEST(UnrolledListTest, Erase) {
    unrolled_list<int> list = {1, 2, 3};
    auto it = list.begin();
    ++it;
    list.erase(it);
    EXPECT_EQ(list.size(), 2);
    EXPECT_EQ(list.front(), 1);
    EXPECT_EQ(list.back(), 3);
}

TEST(UnrolledListTest, Iterator) {
    unrolled_list<int> list = {1, 2, 3};
    auto it = list.begin();
    EXPECT_EQ(*it, 1);
    ++it;
    EXPECT_EQ(*it, 2);
    ++it;
    EXPECT_EQ(*it, 3);
    ++it;
    EXPECT_EQ(it, list.end());
}

TEST(UnrolledListTest, ReverseIterator) {
    unrolled_list<int> list = {1, 2, 3};
    auto rit = list.rbegin();
    EXPECT_EQ(*rit, 3);
    ++rit;
    EXPECT_EQ(*rit, 2);
    ++rit;
    EXPECT_EQ(*rit, 1);
    ++rit;
    EXPECT_EQ(rit, list.rend());
}

TEST(UnrolledListTest, Clear) {
    unrolled_list<int> list = {1, 2, 3};
    list.clear();
    EXPECT_TRUE(list.empty());
    EXPECT_EQ(list.size(), 0);
}

TEST(UnrolledListTest, Empty) {
    unrolled_list<int> list;
    EXPECT_TRUE(list.empty());
    list.push_back(1);
    EXPECT_FALSE(list.empty());
}

TEST(UnrolledListTest, Size) {
    unrolled_list<int> list = {1, 2, 3};
    EXPECT_EQ(list.size(), 3);
    list.pop_back();
    EXPECT_EQ(list.size(), 2);
}

TEST(UnrolledListTest, FrontAndBack) {
    unrolled_list<int> list = {1, 2, 3};
    EXPECT_EQ(list.front(), 1);
    EXPECT_EQ(list.back(), 3);
}

TEST(UnrolledListTest, MaxSize) {
    unrolled_list<int> list;
    EXPECT_GT(list.max_size(), 0);
}

TEST(UnrolledListTest, Swap) {
    unrolled_list<int> list1 = {1, 2, 3};
    unrolled_list<int> list2 = {4, 5};
    swap(list1, list2);
    EXPECT_EQ(list1.size(), 2);
    EXPECT_EQ(list2.size(), 3);
    EXPECT_EQ(list1.front(), 4);
    EXPECT_EQ(list2.front(), 1);
}

TEST(UnrolledListTest, GetAllocator) {
    unrolled_list<int> list;
    auto alloc = list.get_allocator();
    EXPECT_TRUE((std::is_same<decltype(alloc), std::allocator<int>>::value));
}

TEST(UnrolledListTest, EmptyListOperations) {
    unrolled_list<int> list;
    EXPECT_TRUE(list.empty());
    EXPECT_EQ(list.size(), 0);

    EXPECT_THROW(list.pop_front(), std::out_of_range);
    EXPECT_THROW(list.pop_back(), std::out_of_range);

    EXPECT_THROW(list.front(), std::out_of_range);
    EXPECT_THROW(list.back(), std::out_of_range);
}

TEST(UnrolledListTest, LargeData) {
    unrolled_list<int> list;
    const size_t count = 10000;

    for (size_t i = 0; i < count; ++i) {
        list.push_back(i);
    }

    EXPECT_EQ(list.size(), count);
    EXPECT_EQ(list.front(), 0);
    EXPECT_EQ(list.back(), count - 1);

    for (size_t i = 0; i < count; ++i) {
        list.pop_front();
    }

    EXPECT_TRUE(list.empty());
    EXPECT_EQ(list.size(), 0);
}

