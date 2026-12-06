#ifndef W3D_RUNTIME_FRAME_NEW_H
#define W3D_RUNTIME_FRAME_NEW_H

#include <functional>
#include <set>

class Object;

struct NewRuntime {
    const Object* o;
    unsigned serial;
};

struct NewRuntimeLess {
    bool operator()(const NewRuntime& a, const NewRuntime& b) const {
        if (a.o != b.o) return std::less<const Object*>()(a.o, b.o);
        return a.serial < b.serial;
    }
};

// Objetos nacidos en ESTE frame. La identidad incluye el serial: una direccion
// reutilizada no debe confundirse con el objeto anterior. Las notificaciones
// duplicadas colapsan sin cambiar la pertenencia. std::set mantiene C++03 y
// cambia la busqueda de O(S) a O(log S), con S = nacimientos del frame.
class RuntimeFrameNew {
public:
    void add(const NewRuntime& entry) { entries_.insert(entry); }
    bool contains(const NewRuntime& entry) const { return entries_.find(entry) != entries_.end(); }
    bool empty() const { return entries_.empty(); }
    void clear() { entries_.clear(); }

private:
    std::set<NewRuntime, NewRuntimeLess> entries_;
};

#endif // W3D_RUNTIME_FRAME_NEW_H
