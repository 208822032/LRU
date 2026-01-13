/*
key/value 为int 
get/put 为O(1)
list + unordered_map

定位：哈希表 key -> node* / iterator
顺序：双向链表维护使用次序（头最新，尾最旧）
get：命中就把节点挪到头
put：存在就更新并挪头；不存在就插头，满了删尾
*/

#include <list>
#include <unordered_map>
#include <utility>
#include <iostream>

class LRUCache {
public:
    explicit LRUCache(int capacity) : cap_(capacity) {}

    int get(int key){
        auto it = mp_.find(key);
        if(it == mp_.end()) return -1;

        //每当获取一次将其移动到头部
        touch(it);
        return it->second->second;
    }

    void put(int key, int value){
        auto it = mp_.find(key);
        if(it != mp_.end()){
            //更新 移动
            it->second->second = value;
            touch(it);
            return;
        }

        //插入新
        if(cap_ == 0) return;

        if((int)lst_.size() == cap_){
            //淘汰队尾
            int k = lst_.back().first;
            mp_.erase(k);
            lst_.pop_back();
        }

        lst_.emplace_front(key, value);
        mp_[key] = lst_.begin();
    }

private:
    using Node = std::pair<int, int>;
    using It = std::list<Node>::iterator;

    int cap_;
    std::list<Node> lst_;  // front=MRU, back=LRU
    std::unordered_map<int, It> mp_; // key -> iterator

    void touch(std::unordered_map<int, It>::iterator it){
        // splice: move the node to front in O(1)
        lst_.splice(lst_.begin(), lst_, it->second);
        it->second = lst_.begin();
    }
};

int main(){
    
    LRUCache cache = LRUCache(2);
    cache.put(1, 10);
    cache.put(2, 20);

    std::cout << "获取一次key为1的数据 : " << cache.get(1) << std::endl;

    std::cout << "插入一条数据, 发生淘汰" << std::endl;
    cache.put(3, 30);

    std::cout << "缓冲区2被淘汰, 3被插入" << '\n';
    std::cout << "2的值是否存在: " << cache.get(2) << '\n';
    std::cout << "1的值为: " << cache.get(1) << std::endl;
    std::cout << "3的值为: " << cache.get(3) << std::endl;

}

