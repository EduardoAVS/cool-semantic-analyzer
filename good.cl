-- Programas semanticamente validos para exercitar o TP04.

class Base {
  -- Atributo inicializado e metodo com retorno SELF_TYPE.
  a : Int <- 1;

  id() : SELF_TYPE {
    self
  };

  value() : Int {
    a
  };
};

class Child inherits Base {
  -- Atributo adicional e acesso a atributo herdado.
  label : String <- "child";

  -- Override valido: mesma lista de parametros e mesmo retorno.
  value() : Int {
    a + 1
  };

  -- Dispatch estatico; id retorna SELF_TYPE, portanto aqui o tipo final e Base.
  as_base() : Base {
    self@Base.id()
  };

  -- If com lub entre Child e Base, resultado Base.
  choose(flag : Bool) : Base {
    if flag then self else new Base fi
  };

  -- While sempre tem tipo Object.
  loop_test() : Object {
    while false loop a <- a + 1 pool
  };

  -- Let com shadowing valido.
  shadow(x : Int) : Int {
    let x : Int <- x + 1 in x
  };

  -- Case valido com branches de tipos distintos e lub Base.
  case_test(x : Object) : Base {
    case x of
      c : Child => c;
      b : Base => b;
      o : Object => new Base;
    esac
  };

  -- Dispatch dinamico, isvoid, not, complemento aritmetico e chamada de IO.
  all_ops() : SELF_TYPE {
    {
      (new IO).out_string(label);
      if not isvoid label then a <- ~1 + 2 * 3 / 1 else a <- 0 fi;
      self;
    }
  };
};

class Main {
  main() : Object {
    {
      (new Child).value();
      (new Child).as_base();
      (new Child).choose(true);
      (new Child).loop_test();
      (new Child).shadow(4);
      (new Child).case_test(new Base);
      (new Child).all_ops();
    }
  };
};
