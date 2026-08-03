/**
 * @file COM_CIRCULAR_LIST.hpp
 * @author saalr (contact@email.com)
 * @brief Insert a brief description here
 * @date 2024-02-07
 *
 * @copyright Copyright (c) 2024
 *
 */
#ifndef COM_CIRCULAR_LIST_HPP_
#define COM_CIRCULAR_LIST_HPP_

#include <stdint.h>
#include <stdlib.h>

/**
 * @brief A class representing a node in a circular list.
 *
 * @tparam T The type of the item stored in the node.
 * @tparam CAPACITY The capacity of the node.
 */
template <typename T, size_t CAPACITY>
class Node {
public:
	T item[CAPACITY]; ///< The item stored in the node.
	Node* next; ///< Pointer to the next node in the list.

	/**
	 * @brief Default constructor initializing the next pointer to nullptr.
	 */
	Node() : next(nullptr) {}

	/**
	 * @brief Parameterized constructor to initialize the node with an item.
	 *
	 * @param item The item to be stored in the node.
	 * @param size The size of the item.
	 */
	Node(T* item, size_t size) : next(nullptr)
	{
		if (size > CAPACITY)
		{
			return; //("Item size exceeds node capacity.");
		}
		memcpy(this->item, item, size);
	}
};

/**
 * @brief A class representing a circular list.
 *
 * @tparam T The type of the items stored in the list.
 * @tparam MAX_NODES The maximum number of nodes in the list.
 * @tparam CAPACITY The capacity of each node (default is 1).
 */
template <typename T, size_t MAX_NODES, size_t CAPACITY = 1>
class CircularList {
private:
	Node<T, CAPACITY> nodes[MAX_NODES]; ///< Array of nodes.
	size_t count; ///< The number of items in the list.
	size_t headIndex; ///< Index of the head node.
	size_t tail; ///< Index of the tail node.

public:
	/**
	 * @brief Default constructor initializing the list.
	 */
	CircularList() : count(0), headIndex(0), tail(0) {}

	/**
	 * @brief Clears the list, resetting all indices and the count.
	 */
	void clean() {
		count = headIndex = tail = 0;
	}

	/**
	 * @brief Adds an item to the list.
	 *
	 * @param item The item to be added.
	 * @param size The size of the item.
	 * @throws std::runtime_error if the item size exceeds the node capacity.
	 */
	void push(T* item, size_t size) {
		if (size > CAPACITY) {
			return; //"Item size exceeds node capacity.");
		}

		nodes[headIndex] = Node<T, CAPACITY>(item, size);
		headIndex = (headIndex + 1) % MAX_NODES;

		if (headIndex == tail) {
			tail = (tail + 1) % MAX_NODES;
		}

		if (count < MAX_NODES) {
			count++;
		}
	}

	/**
	 * @brief Removes and returns the item from the tail of the list.
	 *
	 * @return The item at the tail of the list.
	 * @throws std::runtime_error if the list is empty.
	 */
	T* pop() {
		if (count == 0) {
			return nullptr; //("Pop operation attempted on an empty list.");
		}
		T* item = nodes[tail].item;
		tail = (tail + 1) % MAX_NODES;
		count--;
		return item;
	}

	/**
	 * @brief Checks if the list is full.
	 *
	 * @return True if the list is full, false otherwise.
	 */
	bool isFull() const {
		return count == MAX_NODES;
	}

	/**
	 * @brief Checks if the list is empty.
	 *
	 * @return True if the list is empty, false otherwise.
	 */
	bool isEmpty() const {
		return count == 0;
	}

	/**
	 * @brief Returns the number of items in the list.
	 *
	 * @return The number of items in the list.
	 */
	size_t getCount() const {
		return count;
	}
};


#endif /* COM_CIRCULAR_LIST_HPP_ */
