// NOTE: Python.h must be included before any standard headers and should be preceded by PY_SSIZE_T_CLEAN definition
#define PY_SSIZE_T_CLEAN
#include <Python.h>

#include "podio/detail/Pythonizations.h"

#include <stdexcept>
#include <string>
namespace podio::detail::pythonizations {

// Callback function for the subscript pythonization
// Checks the bounds before calling the `at` method and raises an IndexError if
// the index is out of range. The check is done here instead of relying on the
// std::out_of_range exception thrown by `at`, because that exception is not
// reliably translated into a python exception on all platforms (e.g. on macOS
// it is not caught by cppyy and terminates the process)
PyObject* subscript(PyObject* self, PyObject* index) {
  if (!PyIndex_Check(index)) {
    PyErr_SetString(PyExc_TypeError, "collection indices must be integers");
    return nullptr;
  }
  const auto size = PyObject_Size(self);
  if (size < 0) {
    return nullptr;
  }
  auto idx = PyNumber_AsSsize_t(index, PyExc_IndexError);
  if (idx == -1 && PyErr_Occurred()) {
    return nullptr;
  }
  if (idx < 0) {
    idx += size;
  }
  if (idx < 0 || idx >= size) {
    PyErr_SetString(PyExc_IndexError, "Index out of range");
    return nullptr;
  }
  PyObject* pyIdx = PyLong_FromSsize_t(idx);
  if (!pyIdx) {
    return nullptr;
  }
  PyObject* result = PyObject_CallMethod(self, "at", "O", pyIdx);
  Py_DECREF(pyIdx);
  return result;
}

// Helper to register the subscript pythonization callback as `__getitem__` method
void pythonize_subscript(PyObject* klass, const std::string& name) {
  static PyMethodDef ml = {"subscript_pythonization", subscript, METH_O, R"(
        Raise an `IndexError` exception if an index is invalid.
        The `__getitem__` will return immutable datatype objects instead of the mutable ones.
  )"};
  auto* func = PyCFunction_New(&ml, klass);
  if (!func) {
    throw std::runtime_error("Failed to create Python subscript function for class " + name);
  }
  auto* method = PyInstanceMethod_New(func);
  if (!method) {
    Py_DECREF(func);
    throw std::runtime_error("Failed to create Python instance method for subscript for class " + name);
  }
  if (0 != PyObject_SetAttrString(klass, "__getitem__", method)) {
    Py_DECREF(method);
    Py_DECREF(func);
    throw std::runtime_error("Failed to set __getitem__ attribute on class " + name);
  }
  Py_DECREF(func);
  Py_DECREF(method);
}

} // namespace podio::detail::pythonizations
