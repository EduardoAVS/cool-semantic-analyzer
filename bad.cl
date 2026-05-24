-- Programa semanticamente invalido com heranca bem formada.
-- Mantemos o grafo valido para o analisador conseguir recuperar e relatar
-- erros de assinaturas, escopos e expressoes na mesma execucao.

class A {
  -- Tipo de inicializacao incompativel.
  x : Int <- "wrong";

  -- Atributo duplicado na mesma classe.
  x : Bool;

  -- Nome self proibido para atributo.
  self : Int;

  -- Formal duplicado e corpo com retorno incompativel.
  dup_formal(a : Int, a : Bool) : Int {
    true
  };

  -- Formal chamado self e tipo SELF_TYPE proibido em formal.
  bad_formal(self : Int, y : SELF_TYPE) : Int {
    0
  };

  -- Tipos declarados inexistentes.
  bad_types(p : MissingType) : AlsoMissing {
    0
  };

  needs_int(a : Int, b : Bool) : Int {
    a
  };
};

class B inherits A {
  -- Redefinicao ilegal de atributo herdado.
  x : Int;

  -- Override invalido: tipo do parametro mudou.
  needs_int(a : Bool, b : Bool) : Int {
    0
  };

  -- Retorno declarado incompativel com o corpo.
  bad_return() : Int {
    "string"
  };
};

class Main {
  -- main invalido: o TP exige main sem parametros.
  main(arg : Int) : Object {
    {
      -- Identificador nao declarado.
      unknown_id;

      -- Atribuicao a self e atribuicao incompativel.
      self <- new Main;
      let n : Int <- "text" in n;

      -- Tipo inexistente em let e new.
      let missing : NoSuchClass <- 0 in missing;
      new Ghost;

      -- Dispatch inexistente, numero errado e tipo errado de argumentos.
      (new A).missing_method();
      (new A).needs_int(1);
      (new A).needs_int("bad", 1);

      -- Dispatch estatico invalido.
      (new A)@SELF_TYPE.needs_int(1, true);
      (new A)@B.needs_int(1, true);

      -- Condicoes nao Bool.
      if 1 then 0 else 1 fi;
      while 1 loop 0 pool;

      -- Operacoes com tipos invalidos.
      1 + "x";
      1 < "x";
      1 = true;
      not 1;
      ~"x";

      -- Case com branch duplicado e variavel self proibida.
      case new A of
        a1 : A => a1;
        a2 : A => a2;
        self : B => self;
      esac;

      0;
    }
  };
};
