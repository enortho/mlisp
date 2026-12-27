(define list (lambda args args))
(define defmacro
  (mlambda (mname arglist . body)
    (list 'define mname (cons 'mlambda (cons arglist body)))))


(defmacro defun (fname arglist . body)
  (list 'define fname (cons 'lambda (cons arglist body))))

(defun null (thing)
  (equal thing ()))

(defun not (thing)
  (if (null thing) 't ()))

(defun map (f l)
  (if (null l)
      l
      (cons (f (car l))
            (map f (cdr l)))))

(defun filter (pred l)
  (if (null l)
      l
      (if (pred (car l))
          (cons (car l) (filter pred (cdr l)))
          (filter pred (cdr l)))))

(defun length (l)
  (if (null l)
      0
      (+ 1 (length (cdr l)))))

(defun append (l1 l2)
  (if (null l1)
      l2
      (cons (car l1) (append (cdr l1) l2))))

(defun caar (x)
  (car (car x)))
(defun cadr (x)
  (car (cdr x)))

(defmacro quasiquote (x)
  (if (consp x)
    (if (equal (car x) 'unquote)
        (cadr x)
        (if (equal (if (consp (car x)) (caar x) nil) 'unquotesplice)
          (list 'append
                (cadr (car x))
                (list 'quasiquote (cdr x)))
          (list 'cons
                (list 'quasiquote (car x))
                (list 'quasiquote (cdr x)))))
    (list 'quote x)))


((lambda (get-value-form-in-let get-label-form-in-let)
    (defmacro let (defs . body)
      `((lambda ,(map get-label-form-in-let defs) ,@body) ,@(map get-value-form-in-let defs))))
  (lambda (def) (if (consp def) (cadr def) nil))
  (lambda (def) (if (consp def) (caar def) def)))

