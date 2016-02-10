function DeclareSubclassExtendsBaseclass(subclass,baseclass)
{
    var descriptors={};
    for (var property in subclass.prototype) {
        descriptors[property] = Object.getOwnPropertyDescriptor(subclass.prototype, property);
    }
    subclass.baseclass = baseclass;
    subclass.prototype = Object.create(subclass.baseclass.prototype);
    for (var property in descriptors) {
        Object.defineProperty(subclass.prototype, property, descriptors[property])
    }
    subclass.prototype.constructor = subclass;
    Object.defineProperty(subclass.prototype, 'constructor', {
        enumerable: false,
        value: subclass
    });
}

var declare = {
    'class' : function(subclass) {
        return {
            'extends' : function(baseclass) {
                DeclareSubclassExtendsBaseclass(subclass,baseclass);
            }
        }
    }
};

