'use strict';

const assert = require('assert');

module.exports = require('../common').runTestWithBuildType(test);

function test (buildType) {
  // binding.gyp builds maybe_ordering.cc twice, as C++17 and as C++20.
  testBinding(require(`../build/${buildType}/binding_maybe_ordering_cpp17.node`), 'C++17');
  testBinding(require(`../build/${buildType}/binding_maybe_ordering_cpp20.node`), 'C++20');
}

function testBinding (binding, standard) {
  assert.strictEqual(binding.cplusplus >= 202002, standard === 'C++20',
    `${standard} build reports C++ version ${binding.cplusplus}`);

  // Each argument is a separate handle, even when the JS values are the same.
  const obj = {};
  const str = ['ab', 'c'].join('');
  assert.strictEqual(binding.equivalentValues(42, 42), true,
    `${standard}: Maybe<Value> holding 42 and 42 should be equivalent`);
  assert.strictEqual(binding.equivalentValues('abc', str), true,
    `${standard}: Maybe<Value> holding 'abc' and 'abc' should be equivalent`);
  assert.strictEqual(binding.equivalentObjects(obj, obj), true,
    `${standard}: Maybe<Object> holding the same object should be equivalent`);
  assert.strictEqual(binding.equivalentStrings('abc', str), true,
    `${standard}: Maybe<String> holding 'abc' and 'abc' should be equivalent`);
  assert.strictEqual(binding.equivalentValues(1, 2), false,
    `${standard}: Maybe<Value> holding 1 and 2 should not be equivalent`);

  assert.strictEqual(binding.countDistinctValues(1, 1, 'a', 'a', obj, obj), 3,
    `${standard}: 1, 1, 'a', 'a', obj, obj should count as 3 distinct values`);
}
