
![](./Images/tronconneuse3.png)

# fxtran
Parse Fortran source code. Decorate source code with XML tags. The result is an XML file which you can search with XPath, modify with the DOM API. 
Round tripping is supported : get back your original or modified source code just by stripping XML tags.

Build and test with CMake (more in the technical documentation) :

```sh
cmake -S . -B build
cmake --build build -j
ctest --test-dir build -j8
cmake --install build --prefix DIRECTORY
```

Provided under the terms of the GNU GPL license.

[Short presentation of fxtran](share/doc/fxtran/fxtran.pdf)

[Parsing and refactoring FORTRAN code with XML](share/doc/fxtran/ARTICLE.md)

[Technical documentation of fxtran: algorithms, technical aspects, user interface](share/doc/fxtran/ARCHITECTURE.md)

[Link to fxtran source repository](https://github.com/pmarguinaud/fxtran)

[.](./googlee67ab9f945bbadc4.html)
