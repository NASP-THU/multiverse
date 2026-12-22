#ifndef __BINARY_TREE_HH__
#define __BINARY_TREE_HH__

void getBtree(int nranks, int rank, int* u, int* d0, int* d1, int* parentChildType);

namespace madEscape {

class BinaryTree  {
  public:
    struct NodeRelations {
        int parent;
        int left_child;
        int right_child;
    };
    
    enum class TreeType { RootMin, RootMax};
    enum class Type { Leaf, Root, Intermediate };
    static inline const char* typeToString(Type type) {
        switch (type) {
            case Type::Leaf: return "Leaf";
            case Type::Root: return "Root";
            case Type::Intermediate: return "Intermediate";
            default: return "Unknown";
        }
    }

    BinaryTree();
    void init(TreeType tree_type, int total_tree_nodes, int start = 0, int stride = 1);
    

    int get_parent_id(int id);
    int get_left_child_id(int id);
    int get_right_child_id(int id);
    int get_self_id(int id);  // Normalize input id to physical id in tree's space
    Type get_node_type(int id);
    int get_node_count() const { return total_tree_nodes; }
    
    // Getter methods for private members (needed for testing)
    TreeType get_tree_type() const { return tree_type; }
    int get_total_tree_nodes() const { return total_tree_nodes; }
    int get_start() const { return start; }
    int get_stride() const { return stride; }
    

private:
    TreeType tree_type;
    int total_tree_nodes;
    int start;
    int stride;

    NodeRelations compute_node_relations(int node_id) const;
    int logical_to_global(int logical_id) const;
};

} 
#endif
