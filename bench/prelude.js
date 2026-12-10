const __fake = new Proxy(function () {}, {
  get: (t, p) => p === Symbol.toPrimitive ? () => '' : p === Symbol.iterator ? function* () {} : p === 'length' ? 0 : __fake,
  apply: () => __fake, construct: () => __fake, set: () => true
});
var document = __fake, location = { hash: '' }, localStorage = { getItem: () => null, setItem() {} };
var addEventListener = () => {}, HTMLDialogElement = __fake;
var setTimeout = f => f();
