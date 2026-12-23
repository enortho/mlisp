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