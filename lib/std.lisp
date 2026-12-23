(define list (lambda args args))
(define defmacro
  (mlambda (mname arglist . body)
    (list 'define mname (cons 'mlambda (cons arglist body)))))


(defmacro defun (fname arglist . body)
  (list 'define fname (cons 'mlambda (cons arglist body))))
