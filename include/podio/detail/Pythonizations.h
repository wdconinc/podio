#ifndef PODIO_DETAIL_PYTHONIZATIONS_H
#define PODIO_DETAIL_PYTHONIZATIONS_H

#include <string>

typedef struct _object PyObject;

namespace podio::detail::pythonizations {

// Callback function for the subscript pythonization
// Calls the `at` method after checking the bounds and raises an IndexError if the index is out of range.
// Negative indices count from the end of the collection
PyObject* subscript(PyObject* klass, PyObject* args);

// Helper to register the subscript pythonization callback as `__getitem__` method
void pythonize_subscript(PyObject* klass, const std::string& name);

} // namespace podio::detail::pythonizations

#endif // PODIO_DETAIL_PYTHONIZATIONS_H
