// ObjectStore.h - handle-based object store for XLL functions (header-only)
//
// An object built by one worksheet function (e.g. a yield curve) is kept in
// DLL memory and identified by a handle string returned to the cell.
// Other functions take that handle as an argument and look the object up.
//
// Two ways to store an object:
//
//   PutObject(L"Curve.SGD", obj)  -> "Curve.SGD@[Book1.xlsx]Sheet1!R5C2"
//       The handle is the calling cell's address, so it stays the same when
//       the cell recalculates; the old object is simply replaced.
//
//   PutObjectId(L"YC", obj)       -> "YC:00000001", "YC:00000002", ...
//       Short sequential handle, new on every calculation, so cells that use
//       the object see a new handle and recalculate. The object the same cell
//       made last time is removed, so recalculating doesn't leak memory.
//
// Call ClearObjects() from xlAutoClose to release everything.
//
// NOT thread-safe: do not register functions that use this with '$'.

#pragma once

#include <windows.h>
#include <cwchar>
#include <map>
#include <memory>
#include <string>
#include <vector>

extern "C" {
#include "xlcall.h"
}

namespace ntu {

    // Base class for anything stored behind a handle
    struct XLObject {
        virtual ~XLObject() {}
    };

    inline std::map<std::wstring, std::shared_ptr<XLObject>>& ObjectMap()
    {
        static std::map<std::wstring, std::shared_ptr<XLObject>> m;
        return m;
    }

    // "[Book1.xlsx]Sheet1!R5C2" for the cell calling the current function
    inline std::wstring CallerAddress()
    {
        std::wstring addr = L"?";
        XLOPER12 caller;
        if (Excel12(xlfCaller, &caller, 0) != xlretSuccess)
            return addr;

        if (caller.xltype == xltypeRef && caller.val.mref.lpmref != NULL &&
            caller.val.mref.lpmref->count > 0)
        {
            const XLREF12& r = caller.val.mref.lpmref->reftbl[0];
            std::wstring sheetName;
            XLOPER12 sheet;
            if (Excel12(xlSheetNm, &sheet, 1, &caller) == xlretSuccess) {
                if (sheet.xltype == xltypeStr)
                    sheetName.assign(sheet.val.str + 1, sheet.val.str[0]);
                Excel12(xlFree, 0, 1, &sheet);
            }
            addr = sheetName + L"!R" + std::to_wstring(r.rwFirst + 1) +
                L"C" + std::to_wstring(r.colFirst + 1);
        }
        Excel12(xlFree, 0, 1, &caller);
        return addr;
    }

    // Store an object and return its handle
    inline std::wstring PutObject(const std::wstring& prefix, std::shared_ptr<XLObject> obj)
    {
        std::wstring key = prefix + L"@" + CallerAddress();
        if (key.size() > 255)            // Excel strings are limited to 255 chars
            key.resize(255);
        ObjectMap()[key] = obj;
        return key;
    }

    // Calling cell -> the PutObjectId handle it returned last
    inline std::map<std::wstring, std::wstring>& CellHandles()
    {
        static std::map<std::wstring, std::wstring> m;
        return m;
    }

    // Next sequential id, shared by all prefixes. Unique within this Excel
    // session; restarts at 1 when the add-in reloads.
    inline unsigned long NextObjectId()
    {
        static unsigned long nextId = 0;
        return ++nextId;
    }

    // Store an object under a short sequential handle, e.g. "YC:00000001",
    // and remove the object the calling cell stored last time.
    inline std::wstring PutObjectId(const std::wstring& prefix, std::shared_ptr<XLObject> obj)
    {
        wchar_t id[16];
        swprintf_s(id, L"%08lX", NextObjectId());
        std::wstring key = prefix + L":" + id;
        ObjectMap()[key] = obj;

        std::wstring cell = CallerAddress();
        if (cell != L"?") {                      // "?" = not called from a cell (e.g. VBA)
            std::wstring& last = CellHandles()[cell];
            if (!last.empty() && last != key)
                ObjectMap().erase(last);
            last = key;
        }
        return key;
    }

    // Release every stored object (call from xlAutoClose)
    inline void ClearObjects()
    {
        ObjectMap().clear();
        CellHandles().clear();
    }

    // Look up a handle; returns nullptr if missing or of the wrong type
    template <class T>
    std::shared_ptr<T> GetObject(LPXLOPER12 handle)
    {
        if (handle == NULL || handle->xltype != xltypeStr)
            return nullptr;
        std::wstring key(handle->val.str + 1, handle->val.str[0]);
        auto it = ObjectMap().find(key);
        if (it == ObjectMap().end())
            return nullptr;
        return std::dynamic_pointer_cast<T>(it->second);
    }

    // ---------- argument helpers ----------

    // Single number or a range/array of numbers; blank cells are skipped
    inline bool ReadNumbers(LPXLOPER12 x, std::vector<double>& out)
    {
        out.clear();
        if (x == NULL) return false;
        if (x->xltype == xltypeNum) { out.push_back(x->val.num); return true; }
        if (x->xltype != xltypeMulti) return false;

        const long n = (long)x->val.array.rows * (long)x->val.array.columns;
        for (long i = 0; i < n; ++i) {
            const XLOPER12& c = x->val.array.lparray[i];
            if (c.xltype == xltypeNum)      out.push_back(c.val.num);
            else if (c.xltype == xltypeNil) continue;
            else                            return false;
        }
        return !out.empty();
    }

    inline bool ReadString(LPXLOPER12 x, std::wstring& s)
    {
        if (x == NULL || x->xltype != xltypeStr) return false;
        s.assign(x->val.str + 1, x->val.str[0]);
        return true;
    }

    // ---------- return helpers (static buffers: valid until the next call) ----------

    inline LPXLOPER12 RetStr(const std::wstring& s)
    {
        static XCHAR buf[256];
        static XLOPER12 x;
        size_t n = s.size() < 255 ? s.size() : 255;
        buf[0] = (XCHAR)n;
        for (size_t i = 0; i < n; ++i) buf[i + 1] = s[i];
        x.xltype = xltypeStr;
        x.val.str = buf;
        return &x;
    }

    inline LPXLOPER12 RetNum(double v)
    {
        static XLOPER12 x;
        x.xltype = xltypeNum;
        x.val.num = v;
        return &x;
    }

    inline LPXLOPER12 RetErr(int err)
    {
        static XLOPER12 x;
        x.xltype = xltypeErr;
        x.val.err = err;
        return &x;
    }

    inline std::wstring Widen(const char* s)
    {
        std::wstring w;
        while (s && *s) w.push_back((wchar_t)(unsigned char)*s++);
        return w;
    }

} // namespace ntu