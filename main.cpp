#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <memory>
#include <iomanip>

using namespace std;

class Discountable {
    public:
        virtual double applyDiscount(double rate) = 0; // Pure virtual function
        virtual ~Discountable() {}
};

class Product : public Discountable {
    protected:
        int id;
        string name;
        double price;
        int stock;

    public:
        // Constructor
        Product(int id, const string& name, double price, int stock) : id(id), name(name), price(price), stock(stock) {}

        virtual ~Product() {} // Virtual destructor

        // Getters
        int getId() const { 
            return id;
        }

        string getName() const { 
            return name;
        }

        double getPrice() const { 
            return price;
        }

        int getStock() const { 
            return stock;
        }

        // Setters
        void setPrice(double p) { 
            price = p;
        
        }
        void setStock(int s) { 
            stock = s; 
        }

        // Update stock with validation
        virtual void updateStock(int change) {
            stock += change;
            if (stock < 0) {
                cout << "[Product] Warning: stock became negative for product " << id << ". Reset to 0.\n";
                stock = 0;
            }
        }

        // Apply discount to the product price
        virtual double applyDiscount(double rate) override {
            if (rate < 0 || rate > 1) {
                cout << "[Product] Invalid discount rate. Must be between 0 and 1.\n";
                return price;
            }
            price = price * (1.0 - rate);
            return price;
        }

        // Compare products by ID
        bool operator==(const Product& other) const {
            return this->id == other.id;
        }

        // Print product details
        virtual void print() const {
            cout << "Product[id=" << id << ", name=\"" << name << "\", price=" << fixed << setprecision(2) << price << ", stock=" << stock << "]\n";
        }
};

class Electronics : public Product {
    double ecoFee;

    public:
        // Constructor
        Electronics(int id, const string& name, double price, int stock, double ecoFee = 2.5) : Product(id, name, price, stock), ecoFee(ecoFee) {}

        virtual ~Electronics() {} // Virtual destructor

        // Override updateStock to add eco fee when stock is increased
        void updateStock(int change) override {
            Product::updateStock(change);
            if (change > 0) {
                price += ecoFee;
                cout << "[Electronics] Eco fee of " << ecoFee << " applied to \"" << name << "\". New price: " << price << "\n";
            }
        }

        // Print electronics details
        void print() const override {
            cout << "Electronics[id=" << id << ", name=\"" << name << "\", price=" << fixed << setprecision(2) << price << ", stock=" << stock << "]\n";
        }
};

class Clothing : public Product {
    string size;

    public:
        // Constructor
        Clothing(int id, const string& name, double price, int stock, const string& size = "M") : Product(id, name, price, stock), size(size) {}

        // Print clothing details
        void print() const override {
            cout << "Clothing[id=" << id << ", name=\"" << name << "\", size=" << size << ", price=" << fixed << setprecision(2) << price << ", stock=" << stock << "]\n";
        }
};

template <typename T>
class InventoryList {
    vector<T> items; // Internal storage

    public:
        // Constructor
        InventoryList() {}

        // Add item to the inventory
        void add(const T& item) {
            items.push_back(item);
        }

        // Remove item by id
        bool removeById(int id) {
            // Use find_if with lambda to locate item
            auto it = find_if(items.begin(), items.end(), [&](const T& t) {
                if constexpr (is_same<T, shared_ptr<Product>>::value) {
                    return t->getId() == id;    // Shared pointer
                }
                else if constexpr (is_pointer<T>::value) {
                    return t->getId() == id;    // raw pointer
                }
                else {
                    return t.getId() == id;    // value type
                }
            });

            // If found, erase it
            if (it != items.end()) {
                items.erase(it);
                return true;
            }
            return false;
        }

        // Find item by id (returns default T if not found)
        T findById(int id) {
            for (auto& it : items) {
                if constexpr (is_same<T, shared_ptr<Product>>::value) {
                    if (it->getId() == id) return it;   // Shared pointer
                }
                else if constexpr (is_pointer<T>::value) {
                    if (it->getId() == id) return it;  // Raw pointer
                }
                else {
                    if (it.getId() == id) return it;    // Value type
                }
            }
            return T();
        }

        // List all items in the inventory
        void listAll() const {
            cout << "InventoryList contents (" << items.size() << " items):\n";
            for (const auto& it : items) {
                if constexpr (is_same<T, shared_ptr<Product>>::value) {
                    it->print();    // Shared pointer
                }
                else if constexpr (is_pointer<T>::value) {
                    it->print();    // Raw pointer
                }
                else {
                    it.print();   // Value type
                }
            }
        }

        // Return size of inventory
        size_t size() const { return items.size(); }

        // Access underlying vector
        const vector<T>& getAll() const { return items; }
};

class ShoppingCart : public Discountable {
    vector<pair<shared_ptr<Product>, int>> cartItems; // Pair of product and quantity

    public:
        // Constructor
        ShoppingCart() {}

        // Operator += : Add product to cart
        ShoppingCart& operator+=(const shared_ptr<Product>& p) {
            // Check stock before adding
            if (p->getStock() <= 0) {
                cout << "[Cart] Cannot add \"" << p->getName() << "\" to cart: out of stock.\n";
                return *this;
            }
            p->updateStock(-1); // Reduce stock when added

            // Check if product already in cart
            for (auto& pair : cartItems) {
                // Compare by product ID
                if (*(pair.first) == *p) {
                    pair.second += 1;
                    return *this;
                }
            }

            // Not found, add new entry
            cartItems.push_back({p, 1});
            return *this;
        }

        // Operator -= : Remove product from cart
        ShoppingCart& operator-=(const shared_ptr<Product>& p) {
            // Find product in cart
            for (auto it = cartItems.begin(); it != cartItems.end(); ++it) {
                // Compare by product ID
                if (*(it->first) == *p) {
                    it->second -= 1;
                    p->updateStock(1); // Return stock when removed

                    // If quantity drops to 0, remove from cart
                    if (it->second <= 0) {
                        cartItems.erase(it);
                    }
                    return *this;
                }
            }
            cout << "[Cart] Product not in cart: " << p->getName() << "\n";
            return *this;
        }

        // Apply discount to all items in cart (does not change product prices)
        double applyDiscount(double rate) override {
            double total = 0.0;
            if (rate < 0 || rate > 1) {
                cout << "[Cart] Invalid discount rate.\n";
                return -1;
            }
            for (auto& pair : cartItems) {
                double oldPrice = pair.first->getPrice();
                double newPrice = oldPrice * (1.0 - rate);
                total += newPrice * pair.second;
            }
            return total;
        }

        // Calculate total price without discount
        double totalPrice() const {
            double total = 0.0;
            for (auto& pair : cartItems) {
                total += pair.first->getPrice() * pair.second;
            }
            return total;
        }

        // Print cart contents
        void print() const {
            cout << "ShoppingCart contents (" << cartItems.size() << " distinct products):\n";
            // If empty
            if (cartItems.empty()) {
                cout << " (empty)\n";
                return;
            }
            for (const auto& p : cartItems) {
                cout << " - ";
                p.first->print();
                cout << " qty=" << p.second << "\n";
            }
            cout << "Cart total (no discounts): " << fixed << setprecision(2) << totalPrice() << "\n";
        }

        // Get total item count in cart
        size_t itemCount() const {
            size_t c = 0;
            for (auto& p : cartItems)
                c += p.second;
            return c;
        }

        // Access cart items (used by Order)
        const vector<pair<shared_ptr<Product>, int>>& getItems() const {
            return cartItems;
        }
};

class Order {
    int orderId;
    vector<pair<shared_ptr<Product>, int>> orderItems;
    static int nextOrderId; // Static member for generating unique order IDs

    public:
        // Constructor
        Order() : orderId(nextOrderId++) {}

        // Add items from shopping cart to order
        void addFromCart(const ShoppingCart& cart) {
            orderItems.clear();
            for (const auto& pair : cart.getItems()) {
                orderItems.push_back(pair);
            }
        }

        // Get order ID
        int getOrderId() const {
            return orderId;
        }

        // Print order details
        void print() const {
            cout << "Order[id=" << orderId << "]\n";
            if (orderItems.empty()) {
                cout << " (no items)\n";
                return;
            }
            double total = 0.0;
            for (const auto& p : orderItems) {
                cout << " - ";
                p.first->print();
                cout << " qty=" << p.second << "\n";
                total += p.first->getPrice() * p.second;
            }
            cout << "Order total: " << fixed << setprecision(2) << total << "\n";
        }
};

// Initialize static member
int Order::nextOrderId = 1000;

int main() {
    // Create inventory (template class)
    InventoryList<shared_ptr<Product>> inventory;

    // Create products
    auto p1 = make_shared<Electronics>(1, "Bluetooth Speaker", 49.99, 5, 1.0);
    auto p2 = make_shared<Clothing>(2, "T-Shirt", 19.99, 10, "L");
    auto p3 = make_shared<Product>(3, "Generic Item", 9.50, 0); // out of stock
    auto p4 = make_shared<Electronics>(4, "Smartphone", 399.99, 2, 3.0);

    // Add to inventory
    inventory.add(p1);
    inventory.add(p2);
    inventory.add(p3);
    inventory.add(p4);
    inventory.listAll();
    cout << "\n";

    // Shopping cart demonstration
    ShoppingCart cart;
    cart += p1; // add speaker
    cart += p2; // add t-shirt
    cart += p3; // out of stock -> should produce an error
    cart += p1; // add another speaker
    cart.print();
    cout << "\n";

    // Demonstrate operator-= (remove items)
    cart -= p2; // remove one t-shirt
    cart.print();
    cout << "\n";

    // Compare products using overloaded operator==
    cout << "Compare p1 and p4 by id: " << ((*p1 == *p4) ? "equal" : "different") << "\n";
    cout << "Compare p1 with itself: " << ((*p1 == *p1) ? "equal" : "different") << "\n\n";

    // Apply discount via Discountable pointer (Polymorphism)
    Discountable* d = p1.get(); // Product (Electronics) is Discountable
    cout << "Applying 10% discount to p1 (modifies price):\n";
    d->applyDiscount(0.10);
    p1->print();
    cout << "\n";

    // Apply discount to the whole cart (temporary calculation)
    double cartAfterDiscount = cart.applyDiscount(0.05); // 5% off
    cout << "Cart total after 5% discount (calculated, not changing product base prices): " << cartAfterDiscount << "\n\n";

    // Inventory remove test
    cout << "Removing product id=3 from inventory (out of stock item):\n";
    if (inventory.removeById(3)) {
        cout << "Removed.\n";
    }
    else {
        cout << "Not found.\n";
    }
    inventory.listAll();
    cout << "\n";

    // Update stock demonstration & overridden behavior
    cout << "Restocking smartphone (id=4) by 5 units:\n";
    p4->updateStock(5); // electronics override applies eco fee to price
    p4->print();
    cout << "\n";

    // Show template usage with a different type: InventoryList<int>
    InventoryList<int> intList;
    intList.add(10);
    intList.add(20);
    cout << "intList size: " << intList.size() << "\n";

    // Demonstrate creating an order from a cart
    cout << "\nCreating an order from the shopping cart:\n";
    Order order1;
    order1.addFromCart(cart);
    order1.print();

    return 0;
}
